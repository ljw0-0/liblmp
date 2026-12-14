target("lmp")
    set_kind("$(kind)")
    add_files("limb/*.c", "lmpn/*.c", "lmpz/**.c", "lmpq/**.c")
    
    set_languages("c99")
    
    add_includedirs(".", "limb", "lmpn")
    add_includedirs(".", {public = true})
    
    add_headerfiles("lmp.h", "pctx.h")

    add_rules("utils.install.cmake_importfiles")
    
    if not is_plat("windows") then
        add_rules("utils.install.pkgconfig_importfiles", {links = {"lmp", "m"}})
        add_links("m", {public = true})
    else
        add_rules("utils.install.pkgconfig_importfiles")
    end
