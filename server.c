#include "library.h"
#include <sys/types.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    typedef SOCKET socket_t;
    #define INVALID_SOCK INVALID_SOCKET
    #define CLOSE_SOCK(s) closesocket(s)
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <unistd.h>
    typedef int socket_t;
    #define INVALID_SOCK (-1)
    #define CLOSE_SOCK(s) close(s)
#endif

/* Small local HTTP server. Run it from the project root directory. */
struct Book books[100];
int count = 0;

static void send_response(socket_t client, const char *status, const char *type, const char *body) {
    char header[512];
    int len = (int)strlen(body);
    snprintf(header, sizeof(header),
        "HTTP/1.1 %s\r\nContent-Type: %s\r\nContent-Length: %d\r\nAccess-Control-Allow-Origin: *\r\nAccess-Control-Allow-Methods: GET, POST, DELETE, OPTIONS\r\nAccess-Control-Allow-Headers: Content-Type\r\nConnection: close\r\n\r\n",
        status, type, len);
    send(client, header, (int)strlen(header), 0);
    send(client, body, len, 0);
}

static void decode(char *s) {
    char *r = s, *w = s;
    while (*r) {
        if (*r == '+') { *w++ = ' '; r++; }
        else if (*r == '%' && isxdigit((unsigned char)r[1]) && isxdigit((unsigned char)r[2])) {
            char hex[3] = {r[1], r[2], 0}; *w++ = (char)strtol(hex, NULL, 16); r += 3;
        } else *w++ = *r++;
    }
    *w = 0;
}

static void get_value(const char *body, const char *key, char *out, size_t cap) {
    char pattern[80];
    snprintf(pattern, sizeof(pattern), "%s=", key);
    const char *p = strstr(body, pattern);
    if (!p) { if (cap) out[0] = 0; return; }
    p += strlen(pattern);
    size_t n = strcspn(p, "&");
    if (n >= cap) n = cap - 1;
    memcpy(out, p, n); out[n] = 0; decode(out);
}

static void json_string(char *out, size_t cap, const char *in) {
    size_t j = 0;
    for (size_t i = 0; in[i] && j + 2 < cap; i++) {
        unsigned char c = (unsigned char)in[i];
        if (c == '"' || c == '\\') { out[j++] = '\\'; out[j++] = (char)c; }
        else if (c >= 32) out[j++] = (char)c;
    }
    out[j] = 0;
}

/* Parse one CSV field, supporting quoted commas and escaped double quotes. */
static int csv_field(const char **cursor, char *out, size_t cap) {
    const char *p = *cursor; size_t j = 0;
    if (*p == '"') {
        p++;
        while (*p) {
            if (*p == '"' && p[1] == '"') { if (j + 1 < cap) out[j++]='"'; p += 2; }
            else if (*p == '"') { p++; break; }
            else { if (j + 1 < cap) out[j++] = *p; p++; }
        }
        while (*p == ' ' || *p == '\t') p++;
        if (*p == ',') p++;
        else if (*p && *p != '\r' && *p != '\n') return 0;
    } else {
        while (*p && *p != ',' && *p != '\r' && *p != '\n') { if (j + 1 < cap) out[j++] = *p; p++; }
        if (*p == ',') p++;
    }
    out[j] = 0; *cursor = p; return 1;
}

static int parse_iso_date(const char *s, int *y, int *m, int *d) {
    char extra;
    if (sscanf(s, "%4d-%2d-%2d%c", y, m, d, &extra) != 3) return 0;
    return *y >= 1 && *m >= 1 && *m <= 12 && *d >= 1 && *d <= daysInMonth(*m, *y);
}

static int valid_book(struct Book *b) {
    return b->title[0] && b->yyyy >= 1 && b->ry >= 1 &&
        b->mm >= 1 && b->mm <= 12 && b->rm >= 1 && b->rm <= 12 &&
        b->dd >= 1 && b->dd <= daysInMonth(b->mm,b->yyyy) &&
        b->rd >= 1 && b->rd <= daysInMonth(b->rm,b->ry) && b->rate >= 0;
}

static void handle_import(socket_t client, const char *body) {
    struct Book imported[100]; int imported_count = 0; char line[1024];
    const char *p = body; int line_no = 0;
    while (*p) {
        size_t n = 0;
        while (*p && *p != '\n' && n + 1 < sizeof(line)) line[n++] = *p++;
        if (*p == '\n') p++;
        line[n] = 0;
        if (n && line[n-1] == '\r') line[n-1] = 0;
        if (!line[0]) continue;
        line_no++;
        if (line_no == 1) continue; /* Header row */
        const char *q = line; char title[100], student[80], due[32], returned[32], rate[32], extra[8];
        if (!csv_field(&q,title,sizeof(title)) || !csv_field(&q,student,sizeof(student)) ||
            !csv_field(&q,due,sizeof(due)) || !csv_field(&q,returned,sizeof(returned)) ||
            !csv_field(&q,rate,sizeof(rate))) {
            send_response(client,"400 Bad Request","application/json","{\"error\":\"Invalid CSV row format. Use columns: Book Title, Student Name, Due Date, Return Date, Fine Rate\"}"); return;
        }
        (void)extra;
        if (imported_count >= 100 || count + imported_count >= 100) {
            send_response(client,"400 Bad Request","application/json","{\"error\":\"The 100-record limit would be exceeded\"}"); return;
        }
        struct Book b; memset(&b,0,sizeof(b));
        snprintf(b.title,sizeof(b.title),"%s",title); snprintf(b.student,sizeof(b.student),"%s",student);
        if (!parse_iso_date(due,&b.yyyy,&b.mm,&b.dd) || !parse_iso_date(returned,&b.ry,&b.rm,&b.rd)) {
            send_response(client,"400 Bad Request","application/json","{\"error\":\"Invalid date. Use YYYY-MM-DD in every row\"}"); return;
        }
        char *end=NULL; b.rate=strtof(rate,&end);
        if (end==rate || *end || !valid_book(&b)) {
            send_response(client,"400 Bad Request","application/json","{\"error\":\"Invalid book title or fine rate\"}"); return;
        }
        b.lateDays=calculateLateDays(b); b.fine=calculateFine(b.lateDays,b.rate);
        imported[imported_count++]=b;
    }
    if (!imported_count) { send_response(client,"400 Bad Request","application/json","{\"error\":\"No data rows found in the file\"}"); return; }
    for (int i=0;i<imported_count;i++) books[count++]=imported[i];
    fileExporter();
    char msg[160]; snprintf(msg,sizeof(msg),"{\"message\":\"Imported %d records and saved CSV\",\"imported\":%d}",imported_count,imported_count);
    send_response(client,"200 OK","application/json",msg);
}

static void serve_file(socket_t client, const char *path) {
    const char *file = !strcmp(path, "/") ? "frontend/index.html" :
                       !strcmp(path, "/style.css") ? "frontend/style.css" :
                       !strcmp(path, "/script.js") ? "frontend/script.js" : NULL;
    if (!file) { send_response(client, "404 Not Found", "text/plain", "Not found"); return; }
    FILE *fp = fopen(file, "rb");
    if (!fp) { send_response(client, "404 Not Found", "text/plain", "Frontend file not found"); return; }
    char data[65536]; size_t n = fread(data, 1, sizeof(data)-1, fp); fclose(fp); data[n] = 0;
    send_response(client, "200 OK", strstr(file, ".css") ? "text/css" : strstr(file, ".js") ? "application/javascript" : "text/html", data);
}

static void handle_client(socket_t client) {
    char req[65536]; int n = (int)recv(client, req, sizeof(req)-1, 0);
    if (n <= 0) return;
    req[n] = 0;
    char method[8] = {0}, path[256] = {0};
    sscanf(req, "%7s %255s", method, path);
    if (!strcmp(method, "OPTIONS")) { send_response(client, "204 No Content", "text/plain", ""); return; }
    char *body = strstr(req, "\r\n\r\n"); body = body ? body + 4 : "";

    if (!strcmp(method, "GET") && (!strncmp(path, "/api/books", 10))) {
        char json[12000] = "["; char item[512], title[220], student[180];
        for (int i=0; i<count; i++) {
            json_string(title, sizeof(title), books[i].title); json_string(student, sizeof(student), books[i].student);
            snprintf(item, sizeof(item), "%s{\"id\":%d,\"title\":\"%s\",\"student\":\"%s\",\"due\":\"%04d-%02d-%02d\",\"returned\":\"%04d-%02d-%02d\",\"days\":%d,\"rate\":%.2f,\"fine\":%.2f}", i?",":"", i, title, student, books[i].yyyy, books[i].mm, books[i].dd, books[i].ry, books[i].rm, books[i].rd, books[i].lateDays, books[i].rate, books[i].fine);
            strncat(json, item, sizeof(json)-strlen(json)-1);
        }
        strncat(json, "]", sizeof(json)-strlen(json)-1); send_response(client, "200 OK", "application/json", json); return;
    }
    if (!strcmp(method, "POST") && !strcmp(path, "/api/import")) { handle_import(client, body); return; }
    if (!strcmp(method, "POST") && !strcmp(path, "/api/add")) {
        if (count >= 100) { send_response(client,"400 Bad Request","application/json","{\"error\":\"Storage is full\"}"); return; }
        struct Book b; char v[256];
        get_value(body,"title",b.title,sizeof(b.title)); get_value(body,"student",b.student,sizeof(b.student));
        get_value(body,"due",v,sizeof(v)); if (sscanf(v,"%d-%d-%d",&b.yyyy,&b.mm,&b.dd)!=3) { send_response(client,"400 Bad Request","application/json","{\"error\":\"Invalid due date\"}"); return; }
        get_value(body,"returned",v,sizeof(v)); if (sscanf(v,"%d-%d-%d",&b.ry,&b.rm,&b.rd)!=3) { send_response(client,"400 Bad Request","application/json","{\"error\":\"Invalid return date\"}"); return; }
        get_value(body,"rate",v,sizeof(v)); b.rate=(float)atof(v);
        if (!b.title[0] || b.rate < 0 || b.mm<1 || b.mm>12 || b.rm<1 || b.rm>12 || b.dd<1 || b.dd>daysInMonth(b.mm,b.yyyy) || b.rd<1 || b.rd>daysInMonth(b.rm,b.ry)) { send_response(client,"400 Bad Request","application/json","{\"error\":\"Please check the entered details\"}"); return; }
        b.lateDays=calculateLateDays(b); b.fine=calculateFine(b.lateDays,b.rate); books[count++]=b;
        send_response(client,"201 Created","application/json","{\"message\":\"Book added\"}"); return;
    }
    if (!strcmp(method,"DELETE") && !strncmp(path,"/api/books?id=",14)) {
        int id=atoi(path+14); if(id<0 || id>=count){send_response(client,"404 Not Found","application/json","{\"error\":\"Record not found\"}");return;}
        for(int i=id;i<count-1;i++) books[i]=books[i+1];
        count--; send_response(client,"200 OK","application/json","{\"message\":\"Deleted\"}"); return;
    }
    if (!strcmp(method,"GET") && !strcmp(path,"/api/export")) { fileExporter(); send_response(client,"200 OK","application/json","{\"message\":\"CSV exported to data/library_fine_summary.csv\"}"); return; }
    if (!strcmp(method,"GET")) { serve_file(client,path); return; }
    send_response(client,"404 Not Found","text/plain","Not found");
}

int main(void) {
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        fprintf(stderr, "WSAStartup failed\n");
        return 1;
    }
#endif

    socket_t server = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    if (server == INVALID_SOCK) {
        perror("socket");
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, (const char *)&opt, sizeof(opt));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(8081);

    if (bind(server, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind");
        CLOSE_SOCK(server);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    if (listen(server, 10) < 0) {
        perror("listen");
        CLOSE_SOCK(server);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    printf("Library Fine Calculator running at http://localhost:8081\nPress Ctrl+C to stop.\n");
    fflush(stdout);

    while (1) {
        socket_t client = accept(server, NULL, NULL);
        if (client == INVALID_SOCK) {
#ifndef _WIN32
            if (errno == EINTR) continue;
#endif
            perror("accept");
            break;
        }
        handle_client(client);
        CLOSE_SOCK(client);
    }

    CLOSE_SOCK(server);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}