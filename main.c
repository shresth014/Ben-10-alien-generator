/*
 * ALIEN DNA GENERATOR
 * A beginner-friendly C-only web server for Windows 10/11.
 *
 * The server, request handling, age validation, random selection and HTML
 * generation are all written in C. The browser receives HTML + CSS.
 * No JavaScript, PHP, Python, Node.js or external web framework is used.
 *
 * Build (MinGW-w64 GCC):
 *   gcc -std=c11 -Wall -Wextra -O2 main.c -o alien_generator.exe -lws2_32
 *
 * Run:
 *   alien_generator.exe
 *   Open http://localhost:8080
 */

#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET socket_t;
#define CLOSESOCKET closesocket
#define INVALID_SOCKET_VALUE INVALID_SOCKET
#define SOCKET_ERROR_VALUE SOCKET_ERROR
#define SHUTDOWN_SEND SD_SEND
#else
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
typedef int socket_t;
#define CLOSESOCKET close
#define INVALID_SOCKET_VALUE (-1)
#define SOCKET_ERROR_VALUE (-1)
#define SHUTDOWN_SEND SHUT_WR
#endif

#define DEFAULT_PORT 8080
#define REQUEST_CAP 16384
#define RESPONSE_CAP 24000

typedef struct {
    const char *name;
    const char *species;
    const char *home;
    const char *power;
    const char *weakness;
    const char *personality;
    const char *look;
    const char *class_name;
} Alien;

static const Alien aliens[] = {
    {"Volt Viper", "Electro-serpent", "Stormglass", "Stores electricity in its scales and releases precise lightning arcs.", "Rubber-like insulation and heavy rain can disrupt its charge.", "Quick-thinking, curious and fiercely protective.", "A sleek emerald serpent with glowing circuit-like markings.", "Energy"},
    {"Magma Mantis", "Thermo-insectoid", "Cinder IX", "Shapes molten rock and launches bursts of controlled heat.", "Cold environments slow its movements and harden its armour.", "Bold, competitive and surprisingly patient.", "A broad-shouldered mantis with obsidian plates and orange seams.", "Elemental"},
    {"Nebula Lynx", "Cosmic feline", "Lunaris", "Makes short gravity-bending leaps and briefly bends light around itself.", "Its camouflage flickers near powerful magnetic fields.", "Independent, observant and playful.", "A silver-blue feline with star-like spots and luminous eyes.", "Cosmic"},
    {"Echo Golem", "Resonant lithoid", "Basaltune", "Turns sound into powerful shockwaves and can sense movement through walls.", "Silence fields and very soft surfaces weaken its resonance.", "Calm, thoughtful and dependable.", "A towering stone figure with glowing rings across its chest.", "Sound"},
    {"Frostbyte Fox", "Cryo-canid", "Glaciera", "Creates ice shields, frozen paths and tiny precision snow bursts.", "Extreme heat rapidly drains its stored cooling energy.", "Clever, mischievous and loyal.", "A white fox-like alien with cyan crystal fur and a frosty tail.", "Cryo"},
    {"Titan Tumble", "Elastic powerhouse", "Boulder Bay", "Absorbs impacts, stretches its limbs and returns force with a bounce.", "Sticky materials can restrict its flexible body.", "Cheerful, fearless and friendly.", "A compact, rubbery giant with oversized hands and green armour.", "Strength"},
    {"Prism Prowler", "Photonic stalker", "Spectrum", "Splits light into dazzling beams and creates decoy after-images.", "Darkness and dusty air reduce its optical tricks.", "Creative, strategic and a little dramatic.", "A slim alien with faceted crystal shoulders and rainbow edges.", "Light"},
    {"Aqua Raptor", "Amphibious swiftclaw", "Pelagion", "Moves at high speed underwater and fires focused water jets.", "Dry heat dehydrates it and reduces its speed.", "Adventurous, energetic and brave.", "A teal aquatic reptile with fin-like arms and a powerful tail.", "Aquatic"},
    {"Chrono Beetle", "Temporal arthropod", "Tick-Tocka", "Can slow its own perception for a few seconds to react with incredible precision.", "The ability cannot reverse time and causes fatigue when overused.", "Methodical, careful and analytical.", "A bronze beetle with a clockwork shell and bright green visor.", "Time"},
    {"Shadow Sprout", "Bio-luminal plant", "Verdantia", "Grows strong vines, creates pollen screens and senses nearby life.", "Fire and polluted soil weaken its plant-based abilities.", "Gentle, empathetic and resourceful.", "A leafy humanoid with glowing seed pods and vine-like fingers.", "Nature"},
    {"Quake Quokka", "Seismic mammaloid", "Rumblewood", "Sends controlled tremors through the ground and detects hidden tunnels.", "It is less effective while airborne or on loose sand.", "Optimistic, stubborn and brave.", "A sturdy marsupial-like alien with stone shoulder pads.", "Earth"},
    {"Nano Naut", "Micro-mechanoid", "Circuita", "Shrinks to tiny sizes, repairs simple machines and slips through narrow gaps.", "Strong electromagnetic pulses can scramble its systems.", "Inventive, focused and witty.", "A small metallic alien with a glowing green core and modular limbs.", "Tech"}
};

#define ALIEN_COUNT (sizeof(aliens) / sizeof(aliens[0]))

static int send_all(socket_t client, const char *data, int length) {
    int sent = 0;
    while (sent < length) {
        int n = send(client, data + sent, length - sent, 0);
        if (n == SOCKET_ERROR_VALUE || n == 0) return 0;
        sent += n;
    }
    return 1;
}

static void send_response(socket_t client, const char *status,
                          const char *content_type, const char *body) {
    char header[512];
    int body_len = (int)strlen(body);
    int header_len = snprintf(header, sizeof(header),
        "HTTP/1.1 %s\r\n"
        "Content-Type: %s; charset=utf-8\r\n"
        "Content-Length: %d\r\n"
        "Connection: close\r\n"
        "Cache-Control: no-store\r\n"
        "X-Content-Type-Options: nosniff\r\n\r\n",
        status, content_type, body_len);
    send_all(client, header, header_len);
    send_all(client, body, body_len);
}

static const char *age_group(int age) {
    if (age <= 17) return "Rookie Explorer";
    if (age <= 35) return "Prime Guardian";
    if (age <= 59) return "Veteran Voyager";
    return "Legendary Sage";
}

static int random_number(int min, int max) {
    return min + rand() % (max - min + 1);
}

static void page_start(char *out, size_t cap, const char *subtitle) {
    snprintf(out, cap,
        "<!DOCTYPE html><html lang=\"en\"><head>"
        "<meta charset=\"UTF-8\"><meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">"
        "<title>Alien DNA Generator</title>"
        "<style>"
        ":root{--green:#9cff35;--dark:#07100b;--panel:#101d14;--muted:#a9b8ad}"
        "*{box-sizing:border-box}body{margin:0;min-height:100vh;color:#f4fff5;"
        "font-family:Arial,Helvetica,sans-serif;background:radial-gradient(ellipse at 50%% 0%%,#173d20 0%%,#08130c 48%%,#030705 100%%)}"
        ".wrap{width:min(940px,92%%);margin:0 auto;padding:34px 0 60px}"
        ".top{display:flex;align-items:center;justify-content:space-between;gap:16px;border-bottom:1px solid #29432e;padding-bottom:18px}"
        ".brand{font-weight:900;letter-spacing:2px;color:var(--green);font-size:14px}"
        ".pill{border:1px solid #4f873b;color:#caffaa;border-radius:99px;padding:7px 12px;font-size:11px;letter-spacing:1px}"
        ".hero{text-align:center;padding:48px 10px 30px}.symbol{width:88px;height:88px;margin:0 auto 20px;border:4px solid var(--green);"
        "border-radius:50%%;display:grid;place-items:center;box-shadow:0 0 24px #8dff3b66, inset 0 0 20px #8dff3b33;font-size:38px;color:var(--green)}"
        "h1{font-size:clamp(32px,7vw,58px);line-height:1;margin:0 0 14px;letter-spacing:-2px}"
        "h1 span{color:var(--green)}.sub{color:var(--muted);line-height:1.6;max-width:590px;margin:0 auto}"
        ".panel{max-width:560px;margin:22px auto 0;background:linear-gradient(145deg,#14251a,#0b140e);border:1px solid #315238;"
        "border-radius:20px;padding:28px;box-shadow:0 18px 60px #0008}"
        "label{display:block;font-weight:700;margin-bottom:10px}.hint{font-size:12px;color:var(--muted);margin:8px 0 18px}"
        "input{width:100%%;padding:16px;border-radius:11px;border:1px solid #47644b;background:#07100b;color:#fff;font-size:18px;outline:none}"
        "input:focus{border-color:var(--green);box-shadow:0 0 0 3px #9cff3522}"
        "button,.btn{display:inline-block;width:100%%;margin-top:16px;padding:16px;border:0;border-radius:11px;background:var(--green);"
        "color:#071006;font-weight:900;letter-spacing:1px;font-size:14px;text-decoration:none;text-align:center;cursor:pointer}"
        "button:hover,.btn:hover{filter:brightness(1.08)}.foot{text-align:center;color:#718477;font-size:11px;margin-top:26px}"
        ".result{max-width:760px;margin:20px auto;background:linear-gradient(145deg,#14251a,#0a120d);border:1px solid #416c45;border-radius:20px;overflow:hidden}"
        ".result-head{padding:24px;background:linear-gradient(110deg,#193d20,#0b160e);border-bottom:1px solid #35583a}"
        ".eyebrow{color:var(--green);font-size:11px;letter-spacing:2px;font-weight:bold}.alien-name{font-size:clamp(30px,6vw,48px);font-weight:900;margin:9px 0 6px}"
        ".meta{color:#c1d2c4;font-size:13px}.result-body{padding:24px}.desc{color:#c3d0c5;line-height:1.65;margin-top:0}"
        ".stats{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:12px;margin-top:20px}"
        ".stat{padding:16px;border:1px solid #2c4731;border-radius:13px;background:#0b160e}.stat b{display:block;color:var(--green);font-size:11px;letter-spacing:1px;margin-bottom:8px}.stat p{margin:0;color:#e4eee5;line-height:1.5;font-size:14px}"
        ".code{display:inline-block;margin-top:14px;padding:8px 11px;border-radius:7px;background:#07100b;border:1px solid #35583a;color:#baff8a;font:12px monospace}"
        ".actions{display:flex;gap:12px;flex-wrap:wrap;margin-top:22px}.actions form{flex:1;min-width:180px}.actions button{margin:0}.actions a{flex:1;min-width:180px}"
        ".back{display:block;text-align:center;color:#baff8a;margin-top:20px;text-decoration:none;font-size:13px}"
        "@media(max-width:560px){.stats{grid-template-columns:1fr}.panel{padding:22px}.wrap{padding-top:22px}.hero{padding-top:36px}}"
        "@media print{body{background:#fff;color:#111}.wrap{width:100%%}.top,.hero,.actions,.back,.foot{display:none}.result{border:1px solid #777;background:#fff;color:#111}.result-head{background:#eaf6e6;color:#111}.meta,.desc,.stat p{color:#222}.stat{background:#fff;border-color:#aaa}.stat b{color:#236b18}}"
        "</style></head><body><main class=\"wrap\">"
        "<div class=\"top\"><div class=\"brand\">◉ OMNITRIX // DNA LAB</div><div class=\"pill\">%s</div></div>",
        subtitle);
}

static void home_page(char *out, size_t cap) {
    page_start(out, cap, "ALIEN IDENTITY SYSTEM");
    size_t used = strlen(out);
    snprintf(out + used, cap - used,
        "<section class=\"hero\"><div class=\"symbol\">✳</div>"
        "<h1>ALIEN <span>DNA</span><br>GENERATOR</h1>"
        "<p class=\"sub\">Your age is the first scan. Enter it to discover an original alien identity, "
        "its home planet, powers, weakness and personality.</p></section>"
        "<section class=\"panel\"><form method=\"POST\" action=\"/generate\">"
        "<label for=\"age\">ENTER YOUR AGE</label>"
        "<input id=\"age\" name=\"age\" type=\"number\" min=\"1\" max=\"120\" required placeholder=\"e.g. 20\">"
        "<p class=\"hint\">Choose an age from 1 to 120. Your alien profile will be generated instantly.</p>"
        "<button type=\"submit\">✳ SCAN MY DNA</button></form></section>"
        "<p class=\"foot\">A fan-made alien generator • Original characters • Powered by C</p>"
        "</main></body></html>");
}

static void result_page(char *out, size_t cap, int age, int reroll) {
    const Alien *a = &aliens[random_number(0, (int)ALIEN_COUNT - 1)];
    int power = random_number(65, 99);
    int agility = random_number(60, 99);
    int defense = random_number(55, 99);
    int code = random_number(10000, 99999);
    char subtitle[100];
    snprintf(subtitle, sizeof(subtitle), "DNA SCAN COMPLETE // SUBJECT AGE %d", age);
    page_start(out, cap, subtitle);
    size_t used = strlen(out);
    snprintf(out + used, cap - used,
        "<section class=\"hero\"><div class=\"symbol\">✳</div>"
        "<h1>IDENTITY <span>FOUND</span></h1>"
        "<p class=\"sub\">The scan matched your profile with an alien life-form. Meet your new transformation.</p></section>"
        "<section class=\"result\"><div class=\"result-head\">"
        "<div class=\"eyebrow\">YOUR ALIEN FORM // %s</div><div class=\"alien-name\">%s</div>"
        "<div class=\"meta\">%s • Home planet: %s</div><div class=\"code\">DNA ID: OM-%05d</div>"
        "</div><div class=\"result-body\"><p class=\"desc\">%s</p>"
        "<div class=\"stats\">"
        "<div class=\"stat\"><b>SPECIAL ABILITY</b><p>%s</p></div>"
        "<div class=\"stat\"><b>WEAKNESS</b><p>%s</p></div>"
        "<div class=\"stat\"><b>PERSONALITY</b><p>%s</p></div>"
        "<div class=\"stat\"><b>APPEARANCE</b><p>%s</p></div>"
        "</div><div class=\"stats\">"
        "<div class=\"stat\"><b>POWER</b><p>%d / 100</p></div>"
        "<div class=\"stat\"><b>AGILITY</b><p>%d / 100</p></div>"
        "<div class=\"stat\"><b>DEFENCE</b><p>%d / 100</p></div>"
        "<div class=\"stat\"><b>YOUR AGE CLASS</b><p>%s</p></div>"
        "</div><div class=\"actions\"><form method=\"POST\" action=\"/generate\">"
        "<input type=\"hidden\" name=\"age\" value=\"%d\"><button type=\"submit\">↻ GENERATE AGAIN</button></form>"
        "<a class=\"btn\" href=\"/\" style=\"margin-top:0\">NEW DNA SCAN</a></div>"
        "<p class=\"back\">To print or save this character card as PDF, press Ctrl + P.</p>"
        "</div></section><p class=\"foot\">This is an original fan-made character profile, not an official Ben 10 character.</p>"
        "</main></body></html>",
        a->class_name, a->name, a->species, a->home, code,
        a->look, a->power, a->weakness, a->personality, a->look,
        power, agility, defense, age_group(age), age);
    (void)reroll;
}

static int parse_age(const char *body, int *age) {
    const char *p = strstr(body, "age=");
    if (!p) return 0;
    p += 4;
    if (!isdigit((unsigned char)*p)) return 0;
    char number[8];
    int i = 0;
    while (isdigit((unsigned char)*p) && i < 7) number[i++] = *p++;
    number[i] = '\0';
    if (*p != '\0' && *p != '&') return 0;
    *age = atoi(number);
    return *age >= 1 && *age <= 120;
}

static void handle_client(socket_t client) {
    char request[REQUEST_CAP];
    int received = 0;
    int header_end = -1;
    int content_length = 0;

    memset(request, 0, sizeof(request));
    while (received < REQUEST_CAP - 1) {
        int n = recv(client, request + received, REQUEST_CAP - 1 - received, 0);
        if (n <= 0) break;
        received += n;
        request[received] = '\0';

        char *end = strstr(request, "\r\n\r\n");
        if (end && header_end < 0) {
            header_end = (int)(end - request) + 4;
            char *cl = strstr(request, "Content-Length:");
            if (cl && cl < end) content_length = atoi(cl + 15);
        }
        if (header_end >= 0 && received >= header_end + content_length) break;
        if (header_end < 0 && received > 8000) break;
    }

    char *body = (header_end >= 0) ? request + header_end : "";
    char page[RESPONSE_CAP];

    if (strncmp(request, "GET / ", 6) == 0 || strncmp(request, "GET /index", 10) == 0) {
        home_page(page, sizeof(page));
        send_response(client, "200 OK", "text/html", page);
    } else if (strncmp(request, "POST /generate ", 15) == 0) {
        int age = 0;
        if (!parse_age(body, &age)) {
            const char *bad =
                "<!doctype html><html><head><meta charset=\"utf-8\"><title>Invalid age</title></head>"
                "<body style=\"background:#07100b;color:white;font-family:Arial;padding:40px\">"
                "<h1 style=\"color:#9cff35\">DNA scan rejected</h1><p>Please enter a whole-number age from 1 to 120.</p>"
                "<a style=\"color:#9cff35\" href=\"/\">Go back</a></body></html>";
            send_response(client, "400 Bad Request", "text/html", bad);
        } else {
            result_page(page, sizeof(page), age, 0);
            send_response(client, "200 OK", "text/html", page);
        }
    } else {
        const char *not_found =
            "<!doctype html><html><head><title>Not found</title></head>"
            "<body style=\"font-family:Arial;background:#07100b;color:white;padding:40px\">"
            "<h1>404 - Page not found</h1><a href=\"/\" style=\"color:#9cff35\">Return home</a></body></html>";
        send_response(client, "404 Not Found", "text/html", not_found);
    }
}

int main(void) {
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        printf("Could not start Winsock.\\n");
        return 1;
    }
#endif

    srand((unsigned int)time(NULL));

    int port = DEFAULT_PORT;
    const char *port_env = getenv("PORT");
    if (port_env && *port_env) {
        int requested = atoi(port_env);
        if (requested > 0 && requested <= 65535) port = requested;
    }

    socket_t server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == INVALID_SOCKET_VALUE) {
        printf("Could not create server socket.\\n");
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

#ifndef _WIN32
    int reuse = 1;
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
#endif

    struct sockaddr_in server_address;
    memset(&server_address, 0, sizeof(server_address));
    server_address.sin_family = AF_INET;
    server_address.sin_addr.s_addr = htonl(INADDR_ANY);
    server_address.sin_port = htons((unsigned short)port);

    if (bind(server_socket, (struct sockaddr *)&server_address,
             sizeof(server_address)) == SOCKET_ERROR_VALUE) {
        printf("Could not bind to port %d. Is another program using it?\\n", port);
        CLOSESOCKET(server_socket);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    if (listen(server_socket, 10) == SOCKET_ERROR_VALUE) {
        printf("Could not start listening.\\n");
        CLOSESOCKET(server_socket);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    printf("\\n============================================\\n");
    printf("       ALIEN DNA GENERATOR - C SERVER\\n");
    printf("============================================\\n");
    printf("Server running at: http://localhost:%d\\n", port);
    printf("Keep this process running while using the site.\\n");
    printf("Press Ctrl+C to stop the server.\\n\\n");

    while (1) {
        socket_t client = accept(server_socket, NULL, NULL);
        if (client == INVALID_SOCKET_VALUE) continue;
        handle_client(client);
#ifdef _WIN32
        shutdown(client, SHUTDOWN_SEND);
#else
        shutdown(client, SHUTDOWN_SEND);
#endif
        CLOSESOCKET(client);
    }

    CLOSESOCKET(server_socket);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
