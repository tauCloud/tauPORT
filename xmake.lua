if os.scriptdir() == os.projectdir() then
    set_project("tauport")
    set_version("0.1.0-alpha.3")
    set_xmakever("3.0.0")

    add_rules("mode.debug", "mode.release", "mode.releasedbg")
    set_languages("cxx23")
    set_warnings("allextra")
    set_encodings("utf-8")
    if is_plat("windows") then
        add_cxxflags("/Zc:preprocessor", "/permissive-", "/Zc:lambda", "/Zc:__cplusplus")
        -- Use the same CRT for the application and its static dependencies in every mode.
        set_runtimes("MD")
    end
    option("tests", {default = true, showmenu = true, description = "Build unit tests"})
    option("tide", {default = false, showmenu = true})
    option("protocol", {default = "anytls", values = {"anytls"}})
    option("tide_dir", {default = "../tauTIDE", showmenu = true})
    local checkout = os.getenv("TAUCLOUD_LOCAL")
    add_repositories(checkout and ("tau-local " .. path.join(checkout, "tauRepo"))
                              or "tau-repo https://github.com/tauCloud/tauRepo.git")
    add_requires("pace 1.3.11", {configs = {
        cxxstandard = "cxx23", -- Match set_languages above. The PACE package defaults to cxx20.
        runtimes = is_plat("windows") and "MD" or nil, -- see set_runtimes above
        tls = true, crypto = "openssl", quic = true, p2p = true, dns = has_config("tide"),
    }})
    add_requires("glaze v9.1.0")
    option("fin_dir", {default = "../tauFIN", showmenu = true})
    includes(path.join(get_config("fin_dir") or "../tauFIN", "net", "endpoint.lua"))
    if has_config("tide") then
        local dir = get_config("tide_dir") or "../tauTIDE"
        includes(path.join(dir, "tau_transfer"), path.join(dir, "tau_proxy"))
    end
    if has_config("tests") then
        add_requires("doctest")
    end
end

target("tau_port_frp")
    set_kind("static")
    add_files("src/frp/*.cpp")
    add_includedirs("include", {public = true})
    add_headerfiles("include/(tau/port/**.hpp)")
    add_packages("pace", {public = true})
target_end()

if has_config("tests") then
    target("tau_port_frp_tests")
        set_kind("binary")
        set_default(false)
        add_files("tests/main.cpp", "tests/frp/**.cpp")
        add_includedirs("tests")
        add_deps("tau_port_frp")
        add_packages("doctest")
        add_defines("DOCTEST_CONFIG_USE_STD_HEADERS")
        add_tests("default")
    target_end()
end

target("tau_port")
    set_kind("static")
    add_files("src/service/*.cpp")
    add_packages("glaze")
    add_deps("tau_port_frp", "tau_endpoint", {public = true})
target_end()

if os.scriptdir() == os.projectdir() then
    if has_config("tests") then
        target("tau_port_export_tests")
            set_kind("binary")
            set_default(false)
            add_files("tests/main.cpp", "tests/site_export_tests.cpp", "app/site_export.cpp")
            add_includedirs("app")
            add_deps("tau_port")
            add_packages("doctest", "glaze")
            add_defines("DOCTEST_CONFIG_USE_STD_HEADERS")
            add_tests("default")
        target_end()
    end
    for _, role in ipairs({"client", "server"}) do
        target("tauport-" .. role)
            set_kind("binary")
            add_files("app/main.cpp")
            if has_config("tests") then
                add_tests("version", {runargs = "--version", plain = true,
                    pass_outputs = "tauport-" .. role .. " 0.1.0-alpha.3\n"})
            end
            add_packages("glaze")
            add_deps("tau_port")
            if role == "server" then
                add_defines("TAUPORT_SERVER")
                add_files("app/site_export.cpp")
            elseif has_config("tide") then
                add_defines("TAUPORT_TIDE")
                add_deps("tau_proxy")
            end
        target_end()
    end
end
