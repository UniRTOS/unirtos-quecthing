"""Build the APP's TLS support. The firmware linker consumes the original P4 archive."""
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory


V4_ADAPTERS = set("""
ctr_drbg_init ctr_drbg_free ctr_drbg_seed ctr_drbg_random entropy_init entropy_free
entropy_func md_setup pk_init pk_parse_key pk_free ssl_close_notify ssl_conf_ca_chain
ssl_conf_own_cert ssl_conf_rng ssl_conf_psk ssl_config_init ssl_config_defaults ssl_free
ssl_get_verify_result ssl_handshake ssl_init ssl_read ssl_set_bio ssl_set_hostname
ssl_set_timer_cb ssl_setup ssl_write x509_crt_init x509_crt_parse x509_crt_free
""".split())
DIRECT = set("""
md_init md_free md_info_from_type md_hmac_starts md_hmac_update md_hmac_finish
net_connect net_init net_free net_recv net_recv_timeout net_send ssl_conf_authmode
ssl_conf_read_timeout ssl_conf_handshake_timeout ssl_config_free
""".split())
LG_ADAPTERS = set("""
md_info_from_type entropy_func ssl_config_defaults ssl_conf_authmode x509_crt_parse
pk_parse_key ssl_conf_own_cert ssl_set_hostname
""".split())
NO_LG_EXPORT = set("""
net_connect net_free net_init net_recv net_recv_timeout net_send md_hmac_finish
md_hmac_starts md_hmac_update
""".split())
CALLBACKS = {"mbedtls_" + fn for fn in (
    "entropy_func", "ctr_drbg_random", "net_send", "net_recv", "net_recv_timeout")}


def run(command):
    subprocess.run(command, check=True)


def symbols(nm, path, mode):
    lines = subprocess.check_output([nm, "-g", mode, path], text=True).splitlines()
    return {line.split()[-1] for line in lines if line and not line.endswith(":")}


def check_call_sites(objdump, archive, routed):
    # Thumb BL preserves the P4 return address used by dispatch.S.
    # P4's other active text relocations are callbacks handled by callbacks.c.
    lines = subprocess.check_output([objdump, "-r", archive], text=True).splitlines()
    section = ""
    for line in lines:
        if line.startswith("RELOCATION RECORDS FOR ["):
            section = line.split("[", 1)[1].split("]", 1)[0]
        fields = line.split()
        if not section.startswith((".text", ".rodata", ".data")) or len(fields) != 3:
            continue
        _, kind, name = fields
        if name not in routed:
            continue
        if kind == "R_ARM_THM_CALL":
            continue
        if kind == "R_ARM_ABS32" and section == ".text.quos_connectRecvTask" and name in CALLBACKS:
            continue
        raise SystemExit(f"Unsupported P4 TLS reference: {section} {kind} {name}")


def providers(version, calls):
    result = {}
    accepted = {"mbedtls_" + name for name in V4_ADAPTERS | DIRECT}
    if calls - accepted:
        raise SystemExit("Unknown P4 TLS imports: " + ", ".join(sorted(calls - accepted)))
    for original in calls:
        name = original[len("mbedtls_"):]
        if version == "1.3":
            result[original] = "qth_compat_" + name if name in V4_ADAPTERS else original
        elif name in LG_ADAPTERS:
            result[original] = "qth_native_" + name
        elif name.startswith(("md_", "net_")):
            result[original] = original
    result.update(mbedtls_ctr_drbg_seed="qth_bind_seed", mbedtls_ssl_set_bio="qth_bind_bio",
                  lwip_close="qth_p4_lwip_close")
    if version == "1.3":
        result.update(mbedtls_ssl_conf_rng="qth_bind_rng", mbedtls_pk_parse_key="qth_bind_key")
    return result


def main(compiler, version, archive, backend, network, callbacks, app_object, response):
    compiler = Path(compiler)
    def tool(name):
        return compiler.with_name("arm-none-eabi-" + name + compiler.suffix)

    nm, ld, objcopy = tool("nm"), tool("ld"), tool("objcopy")
    calls = {n for n in symbols(nm, archive, "--undefined-only") if n.startswith(("mbedtls_", "psa_"))}
    routes = providers(version, calls)
    check_call_sites(tool("objdump"), archive, routes)
    app_object = Path(app_object)
    with TemporaryDirectory(dir=app_object.parent) as name:
        temp = Path(name)
        backend_object = temp / "backend.o"
        roots = sorted(set(routes.values()) | {"__wrap_Quos_connectSslClose"})
        run([ld, "-r", "--gc-sections", *["-u" + symbol for symbol in roots], network, callbacks,
             "--start-group", backend, "--end-group", "-o", backend_object])
        defined = symbols(nm, backend_object, "--defined-only")
        if set(roots) - defined:
            raise SystemExit("Missing TLS providers: " + ", ".join(sorted(set(roots) - defined)))
        # Bind internal APP calls directly, including tail calls into the
        # platform, while preserving ordinary SDK symbol names in the firmware.
        aliases = {fn: "qth_port_" + fn for fn in set(roots) if fn.startswith("mbedtls_")}
        undefined = symbols(nm, backend_object, "--undefined-only")
        aliases.update({fn: "__real_" + fn for fn in undefined.intersection(routes)})
        names = temp / "backend-names.txt"
        names.write_text("".join(a + " " + b + "\n" for a, b in sorted(aliases.items())), encoding="ascii")
        private = temp / "private.o"
        run([objcopy, "--redefine-syms=" + str(names), backend_object, private])

        dispatch = Path(__file__).with_name("dispatch.S").read_text(encoding="utf-8")
        for original, target in sorted(routes.items()):
            destination = aliases.get(target, target)
            dispatch += f"\nQTH_ROUTE {original}, {destination}"
            if original[len("mbedtls_"):] in NO_LG_EXPORT and original.startswith("mbedtls_"):
                dispatch += f"\nQTH_FALLBACK {original}, {destination}"
        asm = temp / "dispatch.S"
        asm.write_text(dispatch + "\n", encoding="ascii")
        gates = temp / "dispatch.o"
        run([compiler, "-mcpu=cortex-m3", "-mthumb", "-c", asm, "-o", gates])
        merged = temp / "support.o"
        run([ld, "-r", private, gates, "-o", merged])
        public = {"__wrap_" + fn for fn in routes} | {"__wrap_Quos_connectSslClose"}
        public.update("mbedtls_" + n for n in NO_LG_EXPORT)
        keep = temp / "app-exports.txt"
        keep.write_text("\n".join(sorted(public)) + "\n", encoding="ascii")
        obj = temp / "qth_app_tls.o"
        run([objcopy, "--keep-global-symbols=" + str(keep), merged, obj])
        flags = temp / "wrappers.rsp"
        flags.write_text("".join("--wrap=" + fn + "\n" for fn in sorted(set(routes) | {"Quos_connectSslClose"})),
                         encoding="ascii")
        flags.replace(response)
        obj.replace(app_object)


if __name__ == "__main__":
    main(*sys.argv[1:])
