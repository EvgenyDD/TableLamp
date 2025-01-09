set(include_dirs . web)

set(srcs 
    "main.c"
    "debounce.c"
    "display.c"
    "pwr.c"
    "ui.c"
    "web/web_common.c"
    "web/ws.c"
    "web/wifi.c")

idf_component_register(
    SRCS "${srcs}" 
    INCLUDE_DIRS "${include_dirs}"
    EMBED_FILES web/page/dist/index.html)