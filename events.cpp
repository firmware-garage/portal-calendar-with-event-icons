#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include "events.h"
#include "Configuration.h"

// Nearest upcoming event of each type, as a day ordinal (days since
// 1970-01-01). 0 means "no event stored". Kept in RTC memory so they
// survive deep sleep, like the weather entries.
RTC_DATA_ATTR int32_t nextBikeEventOrdinal = 0;
RTC_DATA_ATTR int32_t nextBirthdayEventOrdinal = 0;
RTC_DATA_ATTR time_t lastEventSync = 0;

// Howard Hinnant's days-from-civil algorithm: days since 1970-01-01 for a
// proleptic Gregorian date. Handles month/year rollover and leap years,
// so no mktime/DST fiddling is needed for all-day events.
static int32_t daysFromCivil(int year, unsigned month, unsigned day)
{
    year -= month <= 2;
    const int32_t era = (year >= 0 ? year : year - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(year - era * 400);      // [0, 399]
    const unsigned doy = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + day - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + static_cast<int32_t>(doe) - 719468;
}

static int32_t todayOrdinal(const tm* now)
{
    return daysFromCivil(now->tm_year + 1900, now->tm_mon + 1, now->tm_mday);
}

static bool isDigit(char c)
{
    return c >= '0' && c <= '9';
}

// Parses the first 8 digits of a DTSTART value as YYYYMMDD. Returns -1 on
// failure.
static int32_t parseDateDigits(const String& value)
{
    if (value.length() < 8) {
        return -1;
    }
    for (int i = 0; i < 8; ++i) {
        if (!isDigit(value[i])) {
            return -1;
        }
    }
    int year = value.substring(0, 4).toInt();
    int month = value.substring(4, 6).toInt();
    int day = value.substring(6, 8).toInt();
    if (year < 1970 || month < 1 || month > 12 || day < 1 || day > 31) {
        return -1;
    }
    return daysFromCivil(year, month, day);
}

// Case-insensitive substring search. Only used for the two agreed triggers.
static bool containsHashtag(const String& text, const char* hashtag)
{
    String lower = text;
    lower.toLowerCase();
    return lower.indexOf(hashtag) != -1;
}

// One VEVENT block, collected while streaming the feed.
struct IcsEvent
{
    int32_t ordinal = -1; // Event date as a day ordinal, -1 = not parsed
    bool cancelled = false;
    bool hasBike = false;
    bool hasBirthday = false;
};

// Handles a single unfolded ICS line belonging to the current VEVENT.
// Returns true when the line is END:VEVENT and the event is complete.
static bool handleIcsLine(const String& line, IcsEvent& event)
{
    if (line.startsWith("DTSTART")) {
        int colon = line.indexOf(':');
        if (colon == -1) {
            return false;
        }
        String value = line.substring(colon + 1);
        value.trim();
        // Timed events in UTC (ending in 'Z') are converted to the local
        // date, so an event late at night UTC still lands on the right
        // local day. All-day (VALUE=DATE) and floating times use their
        // date part as-is, which is the calendar date the user sees.
        if (value.length() >= 16 && value[8] == 'T' && value.endsWith("Z")) {
            int32_t ordinal = parseDateDigits(value);
            if (ordinal != -1) {
                int hour = value.substring(9, 11).toInt();
                int minute = value.substring(11, 13).toInt();
                int second = value.substring(13, 15).toInt();
                time_t utc = (time_t)ordinal * SECONDS_PER_DAY + hour * 3600 + minute * 60 + second;
                tm local;
                localtime_r(&utc, &local);
                event.ordinal = daysFromCivil(local.tm_year + 1900, local.tm_mon + 1, local.tm_mday);
            }
        } else {
            event.ordinal = parseDateDigits(value);
        }
    } else if (line.startsWith("DESCRIPTION")) {
        // Only the description is scanned, per the agreed spec. The title
        // is deliberately not scanned, so an event called e.g. "Bike shop"
        // does not light up the icon unless its description says #bike.
        // The property may carry parameters (e.g. DESCRIPTION;LANGUAGE=en:),
        // so the value is whatever follows the first ':'.
        int colon = line.indexOf(':');
        if (colon == -1) {
            return false;
        }
        String description = line.substring(colon + 1);
        event.hasBike = containsHashtag(description, "#bike");
        event.hasBirthday = containsHashtag(description, "#birthday");
    } else if (line.startsWith("STATUS:CANCELLED")) {
        event.cancelled = true;
    } else if (line == "END:VEVENT") {
        return true;
    }
    return false;
}

bool refreshCalendarEvents(const tm* now)
{
    if (!now) {
        return false;
    }

    String feedUrl = Config.getIcsFeedUrl();
    if (feedUrl.isEmpty()) {
        // Feature disabled: clear any previously stored events so the
        // display behaves exactly as it did before this feature existed.
        nextBikeEventOrdinal = 0;
        nextBirthdayEventOrdinal = 0;
        return true;
    }

    if (WiFi.status() != WL_CONNECTED) {
        log_w("Calendar feed sync skipped: Wi-Fi not connected");
        return false;
    }

    const int32_t today = todayOrdinal(now);
    int32_t nearestBike = 0;
    int32_t nearestBirthday = 0;

    log_i("Fetching calendar feed"); // The URL itself is a secret token, so it is never logged
    HTTPClient http;
    http.setConnectTimeout(10000);
    http.setTimeout(15000);
    int status;
    WiFiClientSecure secureClient;
    if (feedUrl.startsWith("https://")) {
        // Google's private iCal URLs are HTTPS. The certificate is not
        // pinned/verified here (setInsecure): the device has no CA store
        // configured, and the feed URL itself is a long secret token, so
        // the URL is the credential. See the README note added with this
        // feature before relying on this for anything sensitive.

        secureClient.setInsecure();
        http.begin(secureClient, feedUrl);
        status = http.GET();
    } else {
        http.begin(feedUrl);
        status = http.GET();
    }

    if (status != 200) {
        log_e("Calendar feed request failed with %d", status);
        http.end();
        return false;
    }

    // Stream the feed line by line instead of loading it into RAM: a
    // Google .ics export can be large, and this device has little RAM to
    // spare. Lines starting with a space/tab are continuations of the
    // previous line (ICS line folding) and are unfolded here. The read is
    // bounded by the response Content-Length when the server sends one,
    // so a slow connection cannot truncate the feed mid-event.
    WiFiClient* stream = http.getStreamPtr();
    const int contentLength = http.getSize();
    int bytesRead = 0;
    unsigned long lastDataAt = millis();
    IcsEvent event;
    bool inEvent = false;
    bool feedComplete = false; // Set only when END:VCALENDAR is seen
    String pendingLine;
    while ((contentLength < 0 && (http.connected() || stream->available()))
        || (contentLength >= 0 && bytesRead < contentLength)) {
        if (!stream->available()) {
            if (millis() - lastDataAt > 20000) {
                log_w("Calendar feed stalled, keeping previously stored events");
                break;
            }
            yield();
            continue;
        }
        lastDataAt = millis();
        String rawLine = stream->readStringUntil('\n');
        // Folded (continued) lines start with a space or tab; this has to
        // be checked before trimming, or the leading space is gone.
        const bool folded = rawLine.length() > 0 && (rawLine[0] == ' ' || rawLine[0] == '\t');
        bytesRead += rawLine.length() + 1;
        String line = rawLine;
        line.trim();
        if (line.length() == 0) {
            continue;
        }
        if (folded && pendingLine.length() > 0) {
            pendingLine += line;
            continue;
        }
        if (pendingLine.length() > 0) {
            if (inEvent && handleIcsLine(pendingLine, event)) {
                if (!event.cancelled && event.ordinal >= today) {
                    if (event.hasBike && (nearestBike == 0 || event.ordinal < nearestBike)) {
                        nearestBike = event.ordinal;
                    }
                    if (event.hasBirthday && (nearestBirthday == 0 || event.ordinal < nearestBirthday)) {
                        nearestBirthday = event.ordinal;
                    }
                }
                inEvent = false;
                event = IcsEvent();
            }
        }
        pendingLine = line;
        if (line == "BEGIN:VEVENT") {
            inEvent = true;
            event = IcsEvent();
        } else if (line == "END:VCALENDAR") {
            feedComplete = true;
            break;
        }
    }
    http.end();

    // A stalled or truncated feed must not overwrite the stored event
    // dates: partial results could blank the icons until the next sync.
    // Keep the old dates and report failure so the sync is retried.
    if (!feedComplete) {
        log_e("Calendar feed incomplete, keeping previously stored events");
        return false;
    }

    // Last line in the feed, if it was part of an event.
    if (inEvent && pendingLine.length() > 0 && handleIcsLine(pendingLine, event)) {
        if (!event.cancelled && event.ordinal >= today) {
            if (event.hasBike && (nearestBike == 0 || event.ordinal < nearestBike)) {
                nearestBike = event.ordinal;
            }
            if (event.hasBirthday && (nearestBirthday == 0 || event.ordinal < nearestBirthday)) {
                nearestBirthday = event.ordinal;
            }
        }
    }

    nextBikeEventOrdinal = nearestBike;
    nextBirthdayEventOrdinal = nearestBirthday;
    time(&lastEventSync);
    log_i(
        "Calendar feed sync done: next #bike in %d days, next #birthday in %d days",
        nearestBike ? (int)(nearestBike - today) : -1,
        nearestBirthday ? (int)(nearestBirthday - today) : -1
    );
    return true;
}

int daysUntilEvent(EventType type, const tm* now)
{
    if (!now) {
        return -1;
    }
    int32_t stored = type == EventType::BIKE ? nextBikeEventOrdinal : nextBirthdayEventOrdinal;
    if (stored == 0) {
        return -1;
    }
    return (int)(stored - todayOrdinal(now));
}
