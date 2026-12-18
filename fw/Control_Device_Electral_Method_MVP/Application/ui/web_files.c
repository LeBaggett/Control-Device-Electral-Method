#include "lwip/apps/fs.h"
#include "analyzer_http.h"
#include <string.h>

/* The catalog remains empty until the persistent session service is wired. */
static const char empty_catalog[] =
    "HTTP/1.0 200 OK\r\nContent-Type: application/json\r\n"
    "Cache-Control: no-store\r\nConnection: close\r\nContent-Length: 14\r\n\r\n"
    "{\"reports\":[]}";

int fs_open_custom(struct fs_file *file, const char *name)
{
    const char *data;
    int length;
    if (strcmp(name, "/") == 0 || strcmp(name, "/index.html") == 0) {
        data = (const char *)analyzer_http;
        length = sizeof(analyzer_http);
    } else if (strcmp(name, "/api/reports") == 0) {
        data = empty_catalog;
        length = sizeof(empty_catalog) - 1;
    } else {
        return 0;
    }
    memset(file, 0, sizeof(*file));
    file->data = data;
    file->len = length;
    file->index = length;
    file->flags = FS_FILE_FLAGS_HEADER_INCLUDED;
    return 1;
}

void fs_close_custom(struct fs_file *file)
{
    (void)file;
}
