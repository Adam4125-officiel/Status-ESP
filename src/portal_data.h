// The Status-Portal answer, parsed into plain fixed-size structs, and the parser.
//
// Contract: Status-Portal 1.10.0 or newer, GET /api/device/summary (schema version 1; 1.11.1 for the VMs, 2.2.0 for
// the maintenance impact marker). The
// answer is compact JSON of at most 4096 bytes (9 KB with every extension asked for) whose every list and string
// has a fixed cap; the structs below
// have room for exactly those caps, so nothing here allocates and a hostile or newer portal cannot
// make anything larger. All text is folded to printable ASCII on the way in (ascii.h).
//
// This file and portal_parse.cpp need nothing from the device (no Arduino, no network), so a PC test
// builds them (tools/test_host.sh).
#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef ARDUINO
#include <Arduino.h>
#else
#include <string>
#endif

namespace portal {

// What an answer is held in: the device's String (which the HTTP client fills), std::string on a PC.
// Handing the parser the same type the web server's JSON bodies use lets it share ArduinoJson's
// reader for it, which is about 1.5 KB of flash that a second reader type would cost.
#ifdef ARDUINO
typedef String Text;
#else
typedef std::string Text;
#endif

// Ordered by severity, so "worse" is simply ">". The portal's own precedence is
// down > degraded > maintenance > slow > operational.
enum Status : uint8_t {
  ST_UNKNOWN = 0,
  ST_OPERATIONAL,
  ST_SLOW,
  ST_MAINTENANCE,
  ST_DEGRADED,
  ST_DOWN
};

enum IncidentStatus : uint8_t { INC_UNKNOWN = 0, INC_INVESTIGATING, INC_IDENTIFIED, INC_MONITORING };
enum Severity : uint8_t { SEV_OK = 0, SEV_WARN, SEV_CRIT };
enum AnnouncementType : uint8_t { ANN_INFO = 0, ANN_WARNING, ANN_CRITICAL, ANN_SUCCESS };

// Sections of the answer, as a bit mask (the web interface's six switches, and the `sections=` query).
enum Section : uint8_t {
  SEC_SERVICES = 1,
  SEC_INCIDENTS = 2,
  SEC_MAINTENANCE = 4,
  SEC_RESOURCES = 8,
  SEC_ANNOUNCEMENTS = 16,
  SEC_VMS = 32,           // portal >= 1.11.1: an opt-in section, only sent when it is named
  SEC_ALL = 63
};

// The caps of the contract (UTF-8 bytes; a folded string is never longer).
const size_t MAX_SITE = 24;
const size_t MAX_SERVICE_ITEMS = 40, MAX_SERVICE_NAME = 24;
const size_t MAX_INCIDENT_ITEMS = 3, MAX_INCIDENT_TITLE = 40, MAX_AFFECTED = 32;
const size_t MAX_MAINT_ITEMS = 3, MAX_MAINT_TITLE = 32;
const size_t MAX_DISK_ITEMS = 8, MAX_DISK_NAME = 16;     // with resources=all (portal >= 1.11.0-rc.2); 4 without
const size_t MAX_GPU_ITEMS = 4, MAX_GPU_NAME = 20;
const size_t MAX_JF_TASKS = 3, MAX_JF_TASK_NAME = 28;
const size_t MAX_ANN_ITEMS = 3, MAX_ANN_TITLE = 32, MAX_ANN_TEXT = 80;
const size_t MAX_VM_ITEMS = 10, MAX_VM_NAME = 24, MAX_VM_STATE = 12, MAX_VM_UP = 10;   // portal >= 1.11.1

const int16_t NA = -32768;   // "no value" for the integer readings below (the portal sends null)

struct Service {
  char name[MAX_SERVICE_NAME + 1];
  uint8_t status;               // ST_*; ST_OPERATIONAL only with services=all (portal >= 1.11.0)
  uint16_t ms;                  // latency of the last check, in ms; 0 = not measured (portal >= 1.11.0-rc.3)
};

struct Incident {
  char title[MAX_INCIDENT_TITLE + 1];
  char services[MAX_AFFECTED + 1];
  uint8_t status;               // INC_*
  uint32_t since;               // seconds since 1970 (UTC), 0 = unknown
};

struct Maintenance {
  char title[MAX_MAINT_TITLE + 1];
  char services[MAX_AFFECTED + 1];
  bool active;                  // false = upcoming
  uint32_t starts, ends;        // seconds since 1970 (UTC), 0 = unknown
};

struct Disk {
  char name[MAX_DISK_NAME + 1];
  int16_t pct;                  // used percent, rounded; NA when unknown
  uint8_t sev;                  // SEV_*
  uint16_t freeGb;              // rounded
};

struct Gpu {
  char name[MAX_GPU_NAME + 1];
  int16_t pct;                  // load, rounded; NA when unknown
  uint8_t sev;                  // SEV_*
  uint16_t memUsedDg, memTotalDg;   // video memory in gigabytes, in tenths
  int16_t tempC;                // NA when the card exposes none
};

// What a VM is doing, for its colour: Hyper-V's own state word is kept as text, this is the family it is in.
enum VmKind : uint8_t {
  VM_OTHER = 0,    // Unknown, Other, or a state this firmware has never heard of
  VM_RUNNING,      // Running
  VM_OFF,          // Off
  VM_PAUSED,       // Paused, Saved, FastSaved
  VM_BUSY          // Starting, Stopping, Saving, Pausing, Resuming, FastSaving, Snapshotting
};

struct Vm {
  char name[MAX_VM_NAME + 1];
  char state[MAX_VM_STATE + 1];   // Hyper-V's word: "Running", "Off", "Paused"...
  char up[MAX_VM_UP + 1];         // the portal's short uptime text ("3d 4h"); only means something while running
  uint8_t kind;                   // VM_*
};

struct Announcement {
  char title[MAX_ANN_TITLE + 1];
  char text[MAX_ANN_TEXT + 1];
  uint8_t type;                 // ANN_*
  bool pinned;
};

struct Summary {
  uint8_t sections;             // the sections this answer was read for (a Section mask)
  uint32_t now;                 // the portal's clock, seconds since 1970 (UTC), 0 = unknown
  char site[MAX_SITE + 1];
  uint8_t overall;              // ST_*

  struct {
    bool present;
    uint16_t total, operational, slow, degraded, maintenance, down;
    uint8_t n;
    Service items[MAX_SERVICE_ITEMS];
    // One bit per stored item, set when the service depends on something in maintenance (portal >= 2.2.0, asked
    // for with impact=1; display only, its status is what it was). All clear against an older portal.
    uint8_t impacted[(MAX_SERVICE_ITEMS + 7) / 8];
  } services;

  struct {
    bool present;
    uint16_t open;
    uint8_t n;
    Incident items[MAX_INCIDENT_ITEMS];
  } incidents;

  struct {
    bool present;
    uint16_t active, upcoming;
    uint8_t n;
    Maintenance items[MAX_MAINT_ITEMS];
  } maintenance;

  // present == false: the portal could not read its resources (the whole value is null), or the
  // section was not asked for.
  struct {
    bool present;
    int16_t cpu;                // percent, NA when unknown
    uint8_t cpuSev;
    int16_t cpuTempC;           // NA when unknown (most hosts expose nothing)
    int16_t mem;                // percent, NA when unknown
    uint8_t memSev;
    uint16_t memUsedDg, memTotalDg;   // gigabytes, in tenths
    float netUp, netDown;       // MB/s, negative when unknown
    uint8_t diskCount;          // how many disks the portal sees (the fullest ones are listed)
    uint8_t n;
    Disk disks[MAX_DISK_ITEMS];
    uint8_t gpuCount;           // how many GPUs the portal sees (only sent with resources=all)
    uint8_t gpuN;
    Gpu gpus[MAX_GPU_ITEMS];
  } resources;

  // What Jellyfin is doing (portal >= 1.11.0-rc.4, asked for with jellyfin=1). It is in the header of the
  // answer, not in a section, so it is here whichever sections were switched on. Idle: both are 0.
  struct {
    uint8_t transcodes;         // transcodes running now
    uint8_t taskN;              // scheduled tasks it is running (trickplay generation, a library scan...)
    char task[MAX_JF_TASKS][MAX_JF_TASK_NAME + 1];
  } jellyfin;

  struct {
    bool present;
    uint16_t count;
    uint8_t n;
    Announcement items[MAX_ANN_ITEMS];
  } announcements;

  // The Hyper-V VMs (portal >= 1.11.1, only with sections=...,vms). present == false: the portal is older,
  // could not read its VM list (null), or the section was not asked for. No VMs at all is present, total 0.
  struct {
    bool present;
    uint16_t total, running;    // how many VMs the portal sees, and how many of them are running
    uint8_t n;
    Vm items[MAX_VM_ITEMS];
  } vms;
};

enum ParseResult : uint8_t {
  PARSE_OK = 0,
  PARSE_NOT_JSON,      // empty, truncated or malformed: the message says which
  PARSE_UNEXPECTED,    // JSON, but not a Status-Portal summary
  PARSE_VERSION        // a schema version this firmware does not know
};

// Reads an answer into `out` (which is cleared first). `sections` is the mask the
// request asked for: only those parts are looked at, whatever else the portal sent. On failure
// `error` (up to errorCap bytes) holds a short reason for the diagnostics, "bad JSON: IncompleteInput
// (812 B)" for example. Allocates only the ArduinoJson document, and frees it before returning.
ParseResult parse(const Text &body, uint8_t sections, Summary &out, char *error, size_t errorCap);

// "2026-10-06T12:00:00Z" -> seconds since 1970 (UTC); 0 when it is not exactly that shape.
uint32_t parseTimestamp(const char *iso);

// "operational", "slow", "maintenance", "degraded" or "down" (the portal's own words); "unknown" otherwise.
inline const char *statusName(uint8_t s) {
  switch (s) {
    case ST_OPERATIONAL: return "operational";
    case ST_SLOW: return "slow";
    case ST_MAINTENANCE: return "maintenance";
    case ST_DEGRADED: return "degraded";
    case ST_DOWN: return "down";
    default: return "unknown";
  }
}

// Jellyfin is transcoding or running a scheduled task.
inline bool jellyfinBusy(const Summary &d) { return d.jellyfin.transcodes || d.jellyfin.taskN; }

// Is stored service `i` impacted by a maintenance it depends on? (Never, against a portal older than 2.2.0.)
inline bool serviceImpacted(const Summary &d, uint8_t i) {
  return i < MAX_SERVICE_ITEMS && (d.services.impacted[i >> 3] >> (i & 7)) & 1;
}

// Worse of two statuses.
inline uint8_t worse(uint8_t a, uint8_t b) { return a > b ? a : b; }

}  // namespace portal
