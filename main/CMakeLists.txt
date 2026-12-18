set(include_dirs . console web)

set(srcs 
    "main.c"
    "debounce.c"
    "display.c"
    "pwr.c"
    "ui.c"
    "console_cb.c"
    "console/console.c"
    "console/console_cb_utils.c"
    "web/dns_server.c"
    "web/time_wrapper.c"
    "web/web_common.c"
    "web/ws.c"
    "web/wifi.c")

idf_component_register(
    SRCS "${srcs}" 
    INCLUDE_DIRS "${include_dirs}"
    EMBED_FILES web/page/dist/index.html)