#include <ascript.h>
#include <cstdio>

int main() {
    alx::script::engine* eng = alx::script::engine::create();
    eng->set_extend("add", [](alx::script::fwrap& _fw) {
        _fw.freturn(alx::variant(_fw[0].to<alx::int_64>() + _fw[1].to<alx::int_64>()));
    });

    const alx::bytes src("var s = 0; for (var i = 1; i <= 10; i += 1) { s = $add(s, i); } return s;");
    alx::script::result r1 = eng->exec(alx::bytes_view(src), "");
    if (r1.error != alx::script::error_type::NoError || r1.value.to<alx::int_64>() != 55) {
        std::fprintf(stderr, "exec failed\n");
        delete eng;
        return 1;
    }

    // Round-trip: compile with LZ4 compression + AES-256-GCM encryption
    alx::script::compile_options opt;
    opt.compress = true;
    opt.enc_key = alx::bytes("0123456789abcdef0123456789abcdef");
    alx::bytes axp = eng->compile(alx::bytes_view(src), "", opt);
    if (axp.empty()) {
        std::fprintf(stderr, "compile failed\n");
        delete eng;
        return 2;
    }

    eng->set_hook(
        [](alx::script::hook_info& _hi) -> bool {
            if (_hi.type == alx::script::hook_event::verify && _hi.key) {
                *_hi.key = alx::bytes("0123456789abcdef0123456789abcdef");
            }
            return true;
        },
        nullptr, 0);

    eng->reset();
    alx::script::result r2 = eng->exec(alx::bytes_view(axp), "");
    delete eng;
    if (r2.error != alx::script::error_type::NoError || r2.value.to<alx::int_64>() != 55) {
        std::fprintf(stderr, "axp exec failed\n");
        return 3;
    }
    std::printf("OK: exec=%lld, axp(lz4+aes-256-gcm)=%lld (%zu bytes)\n",
                static_cast<long long>(r1.value.to<alx::int_64>()),
                static_cast<long long>(r2.value.to<alx::int_64>()),
                axp.size());
    return 0;
}
