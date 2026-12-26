if os.scriptdir() == os.projectdir() then
    set_project("tauport")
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
    add_repositories("tau-repo https://github.com/tauCloud/tauRepo.git")
    add_requires("pace 1.3.3", {configs = {
        cxxstandard = "cxx23", -- Match set_languages above. The PACE package defaults to cxx20.
        runtimes = is_plat("windows") and "MD" or nil, -- see set_runtimes above
        tls = true, crypto = "openssl",
    }})
    if has_config("tests") then
        add_requires("doctest")
    end
end

target("tau_port_frp")
    set_kind("static")
    add_files("src/**.cpp")
    add_includedirs("include", {public = true})
    add_headerfiles("include/(tau/port/**.hpp)")
    add_packages("pace", {public = true})
target_end()

if has_config("tests") then
    target("tau_port_frp_tests")
        set_kind("binary")
        set_default(false)
        add_files("tests/**.cpp")
        add_includedirs("tests")
        add_deps("tau_port_frp")
        add_packages("doctest")
        add_defines("DOCTEST_CONFIG_USE_STD_HEADERS")
        add_tests("default")
    target_end()
end
