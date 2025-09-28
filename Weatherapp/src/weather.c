#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <curl/curl.h>
#include <stdbool.h>
#include "weather.h"
#include "utils.h"

struct Memory {
    char *response;
    size_t size;
};

// Lista städer
static const char *stader[] = {
    "Stockholm:59.3293:18.0686", "Göteborg:57.7089:11.9746", "Malmö:55.6050:13.0038",
    "Uppsala:59.8586:17.6389", "Västerås:59.6099:16.5448", "Örebro:59.2741:15.2066",
    "Linköping:58.4109:15.6216", "Helsingborg:56.0465:12.6945", "Jönköping:57.7815:14.1562",
    "Norrköping:58.5877:16.1924", "Lund:55.7047:13.1910", "Gävle:60.6749:17.1413",
    "Sundsvall:62.3908:17.3069", "Umeå:63.8258:20.2630", "Luleå:65.5848:22.1567",
    "Kiruna:67.8558:20.2253"
};


static int antalStader = sizeof(stader) / sizeof(stader[0]);

// Enkel callback för att spara data från libcurl i minnet.
static size_t WriteCallback(void *data, size_t size, size_t nmemb, void *userp) {
    size_t bytes = size * nmemb;  // Hur många bytes att lägga till.
    if (bytes == 0) return 0;     // Inget att göra? Sluta här.
    
    struct Memory *mem = userp;   // Pekare till vårt minnesobjekt.
    char *newbuf = realloc(mem->response, mem->size + bytes + 1);  // Gör bufferten större.
    if (!newbuf) return 0;        // Misslyckades? Returnera fel.
    
    mem->response = newbuf;       // Använd den nya bufferten.
    memcpy(mem->response + mem->size, data, bytes);  // Kopiera in ny data.
    mem->size += bytes;           // Uppdatera total storlek.
    mem->response[mem->size] = '\0';  // Lägg till noll-slut för sträng.
    
    return bytes;                 // Säg att allt gick bra.
}

void visaStader() {
    printf("\n=====================================================\n");
    printf("             🌍  Tillgängliga städer  🌍             \n");
    printf("=====================================================\n\n");

    for (int i = 0; i < antalStader; i++) {
        char namn[100];
        sscanf(stader[i], "%99[^:]", namn);

        printf(" %2d) 🏙️  %-20s\n", i + 1, namn);
    }

    printf("\n=====================================================\n");
    printf("   📌 Välj en stad genom att ange dess nummer\n");
    printf("=====================================================\n\n");
}



static const char* oversattVaderkod(int code) {
    switch (code) {
        case 1: case 2: case 3: return "⛅ Molnigt";
        case 45: case 48: return "🌫️ Dimma";
        case 51: case 53: case 55: return "🌦️ Duggregn";
        case 61: case 63: case 65: return "🌧️ Regn";
        case 71: case 73: case 75: return "❄️ Snöfall";
        case 80: case 81: case 82: return "🌧️ Skurar";
        case 95: return "⛈️ Åska";
        case 0: return "☀️ Klart";
        default: return "❓ Okänt väder";
    }
}

void visaVaderdata(const char *json) {
    char *cw = strstr(json, "\"current_weather\":");
    if (!cw) {
        printf("\n❌ Kunde inte hitta väderdata i JSON.\n");
        return;
    }

    printf("\n=====================================================\n");
    printf("             📊  Aktuellt väder just nu  📊          \n");
    printf("=====================================================\n\n");

    // Temperatur
    char *pos = strstr(cw, "\"temperature\":");
    if (pos) {
        pos += 14;
        while (*pos == ' ' || *pos == '\t') pos++;
        printf(" 🌡️  Temperatur:        %.1f °C\n", atof(pos));
    }

    // Vindhastighet
    pos = strstr(cw, "\"windspeed\":");
    if (pos) {
        pos += 12;
        while (*pos == ' ' || *pos == '\t') pos++;
        printf(" 💨 Vindhastighet:      %.1f m/s\n", atof(pos));
    }

    // Vindriktning
    pos = strstr(cw, "\"winddirection\":");
    if (pos) {
        pos += 16;
        while (*pos == ' ' || *pos == '\t') pos++;
        printf(" 🧭 Vindriktning:       %.0f°\n", atof(pos));
    }

    // Väderkod
    pos = strstr(cw, "\"weathercode\":");
    if (pos) {
        pos += 15;
        while (*pos == ' ' || *pos == '\t') pos++;
        printf(" 🌦️  Väder:             %s\n", oversattVaderkod(atoi(pos)));
    }

    printf("\n-----------------------------------------------------\n");
    printf("               ⏱️  Timdata (just nu)                 \n");
    printf("-----------------------------------------------------\n\n");

    // Luftfuktighet
    pos = strstr(json, "\"relativehumidity_2m\":[");
    if (pos) {
        pos += 23;
        printf(" 💧 Luftfuktighet:      %.0f %%\n", atof(pos));
    }

    // Nederbörd
    pos = strstr(json, "\"precipitation\":[");
    if (pos) {
        pos += 16;
        printf(" 🌧️  Nederbörd:         %.1f mm\n", atof(pos));
    }

    // Molnighet
    pos = strstr(json, "\"cloudcover\":[");
    if (pos) {
        pos += 13;
        printf(" ☁️ Molnighet:          %.0f %%\n", atof(pos));
    }

    // Lufttryck
    pos = strstr(json, "\"pressure_msl\":[");
    if (pos) {
        pos += 15;
        printf(" 🔽 Lufttryck:          %.0f hPa\n", atof(pos));
    }

    // Känns som
    pos = strstr(json, "\"apparent_temperature\":[");
    if (pos) {
        pos += 23;
        printf(" 🤔 Känns som:          %.1f °C\n", atof(pos));
    }

    // Daggpunkt
    pos = strstr(json, "\"dewpoint_2m\":[");
    if (pos) {
        pos += 15;
        printf(" 💦 Daggpunkt:          %.1f °C\n", atof(pos));
    }

    // Sikt
    pos = strstr(json, "\"visibility\":[");
    if (pos) {
        pos += 13;
        printf(" 👁️  Sikt:              %.0f m\n", atof(pos));
    }

    printf("\n-----------------------------------------------------\n");
    printf("               🌅  Dagens prognos                     \n");
    printf("-----------------------------------------------------\n\n");

    // Soluppgång
    pos = strstr(json, "\"sunrise\":[");
    if (pos) {
        pos += 11;
        char sunrise[20];
        sscanf(pos, "\"%19[^\"]", sunrise);
        printf(" 🌅 Soluppgång:         %s\n", sunrise);
    }

    // Solnedgång
    pos = strstr(json, "\"sunset\":[");
    if (pos) {
        pos += 10;
        char sunset[20];
        sscanf(pos, "\"%19[^\"]", sunset);
        printf(" 🌇 Solnedgång:         %s\n", sunset);
    }

    // Max temp
    pos = strstr(json, "\"temperature_2m_max\":[");
    if (pos) {
        pos += 22;
        printf(" 📈 Max temp idag:      %.1f °C\n", atof(pos));
    }

    // Min temp
    pos = strstr(json, "\"temperature_2m_min\":[");
    if (pos) {
        pos += 22;
        printf(" 📉 Min temp idag:      %.1f °C\n", atof(pos));
    }

    // Max vind
    pos = strstr(json, "\"windspeed_10m_max\":[");
    if (pos) {
        pos += 23;
        printf(" 🌬️ Max vind idag:     %.1f m/s\n", atof(pos));
    }

    // Nederbörd timmar
    pos = strstr(json, "\"precipitation_hours\":[");
    if (pos) {
        pos += 25;
        printf(" 🕒 Nederbörd timmar:   %.0f h\n", atof(pos));
    }

    printf("\n=====================================================\n\n");
}

void hamtaVader() {
    visaStader(); // visa numrerad lista först

    int val;
    printf("👉 Välj en stad (nummer): ");
    if (scanf("%d", &val) != 1) return;

    if (val < 1 || val > antalStader) {
        printf("❌ Ogiltigt val.\n");
        return;
    }

    char stad[100];
    double lat, lon;

    // Hämta stadens namn + koordinater från listan
    if (sscanf(stader[val - 1], "%99[^:]:%lf:%lf", stad, &lat, &lon) != 3) {
        printf("❌ Kunde inte tolka data för stad %d.\n", val);
        return;
    }

    char url[512];
    snprintf(url, sizeof(url),
        "https://api.open-meteo.com/v1/forecast?"
        "latitude=%.4f&longitude=%.4f"
        "&current_weather=true"
        "&hourly=temperature_2m,relativehumidity_2m,precipitation,cloudcover,pressure_msl,"
        "windspeed_10m,winddirection_10m,apparent_temperature,dewpoint_2m,visibility"
        "&daily=sunrise,sunset,uv_index_max,precipitation_sum,"
        "temperature_2m_max,temperature_2m_min,windspeed_10m_max,precipitation_hours"
        "&timezone=auto",
        lat, lon);

    printf("\n🔎 Hämtar väderdata för %s (lat: %.4f, lon: %.4f)\n", stad, lat, lon);

    CURL *curl = curl_easy_init();
    if (!curl) return;

    struct Memory chunk = { .response = malloc(1), .size = 0 };
    if (!chunk.response) {
        curl_easy_cleanup(curl);
        return;
    }

    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &chunk);

    CURLcode res = curl_easy_perform(curl);
    if (res == CURLE_OK) {
        printf("\n🌤️ Väderrapport för %s:\n", stad);
        visaVaderdata(chunk.response);   // Tolkar och visar JSON-data
        saveJSON(stad, chunk.response);  // Sparar väderdatan i fil
        printf("\n");

    } else {
        fprintf(stderr, "❌ CURL-fel: %s\n", curl_easy_strerror(res));
    }
    free(chunk.response);
    curl_easy_cleanup(curl);
}