#include "global.h"

#ifndef PORTALCALENDAR_EVENTS_H
#define PORTALCALENDAR_EVENTS_H

/**
 * Event types that can light up a custom chamber icon.
 * Bike and birthday are the only two for now; the trigger for each is a
 * hashtag in a Google Calendar event's description: #bike / #birthday.
 */
enum class EventType : uint8_t
{
    BIKE = 0,
    BIRTHDAY = 1,
};

/**
 * Time of the last successful calendar feed sync (0 = never).
 * Reset in onSettingsSaved() when the configuration changes.
 */
extern time_t lastEventSync;

/**
 * Fetches the configured Google Calendar iCal (.ics) feed and records the
 * nearest upcoming #bike / #birthday event of each type. The event dates
 * (not a day count) are stored in RTC memory, so the display can work out
 * how many days away an event is on each daily refresh even if the fetch
 * happened hours earlier.
 *
 * Returns true on success (or when no feed URL is configured, in which case
 * any previously stored events are cleared). On a fetch/parse failure the
 * previously stored events are kept and false is returned, so a transient
 * network failure does not blank the icons.
 *
 * The caller must already be connected to Wi-Fi, and `now` must be the
 * current local time (after the NTP/timezone syncs).
 */
bool refreshCalendarEvents(const tm* now);

/**
 * Days from today (`now`) until the nearest stored event of the given type:
 * 0 = today, 1 = tomorrow, ... Returns -1 when there is no stored event of
 * that type, or when the nearest stored event is already in the past.
 * The caller decides the display window; the agreed window is 0-7 days.
 */
int daysUntilEvent(EventType type, const tm* now);

#endif // PORTALCALENDAR_EVENTS_H
