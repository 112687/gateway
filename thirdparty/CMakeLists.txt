# ==================== cJSON ====================

add_library(cjson STATIC
    json/cJSON.c
)

target_include_directories(cjson PUBLIC
    .
    json
)

# ==================== Log ====================

add_library(log STATIC
    log/log.c
)

target_include_directories(log PUBLIC
    .
    log
)