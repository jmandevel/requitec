target_sources(
    requite
    PRIVATE
        build.cpp
        generate.cpp
        context.cpp
        emit.cpp
        options.cpp
        parse.cpp
        situate.cpp
        tokenize.cpp
)

target_sources(
    requitec
    PRIVATE
        main.cpp
)
