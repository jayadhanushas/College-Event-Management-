// ============================================================================
//  U26CS391 - Problem Solving using C++
//  Project 34: College Event Registration & Participation Management System
//  Module 2.1 : Event and Venue Management   (menu-driven, console based)
//
//  Build : g++ -std=c++17 -Wall -Wextra -o event_venue event_venue.cpp
//  Run   : ./event_venue
//
//  Persistence: venues.txt (text, pipe-separated), events.dat (binary),
//               events.txt (human readable backup, written on save only)
// ============================================================================
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <memory>
#include <queue>
#include <set>
#include <sstream>
#include <stack>
#include <stdexcept>
#include <string>
#include <vector>
using namespace std;

// ----------------------------------------------------------------------------
//  Exceptions
// ----------------------------------------------------------------------------
class AppException : public runtime_error {
public:
    explicit AppException(const string& m) : runtime_error(m) {}
};
class InputEnded : public AppException {
public:
    InputEnded() : AppException("Input stream closed") {}
};

// ----------------------------------------------------------------------------
//  Templates (function templates, specialization, class template)
// ----------------------------------------------------------------------------
template <typename T>
string toStr(const T& v) { ostringstream o; o << v; return o.str(); }
template <>
string toStr<bool>(const bool& v) { return v ? "Yes" : "No"; }

template <typename T>
void requireRange(const string& field, T v, T lo, T hi) {
    if (v < lo || v > hi)
        throw AppException(field + " must be between " + toStr(lo) + " and " +
                           toStr(hi) + " (got " + toStr(v) + ")");
}

template <typename K>
class Counter {                       // simple frequency counter
    map<K, int> m;
public:
    void add(const K& k) { ++m[k]; }
    int get(const K& k) const { auto it = m.find(k); return it == m.end() ? 0 : it->second; }
    const map<K, int>& all() const { return m; }
};

template <typename T>
void putRaw(ostream& o, const T& v) { o.write(reinterpret_cast<const char*>(&v), sizeof(T)); }
template <typename T>
void getRaw(istream& i, T& v) {
    if (!i.read(reinterpret_cast<char*>(&v), sizeof(T)))
        throw AppException("Data file is truncated or corrupt");
}
// ----------------------------------------------------------------------------
//  Small utilities
// ----------------------------------------------------------------------------
inline bool isLeap(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }
inline int daysInMonth(int y, int m) {
    static const int d[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return (m == 2 && isLeap(y)) ? 29 : d[m - 1];
}
string trim(const string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}
string lower(string s) { for (char& c : s) c = (char)tolower((unsigned char)c); return s; }
string fit(const string& s, size_t w) { return s.size() <= w ? s : s.substr(0, w - 2) + ".."; }
vector<string> split(const string& s, char d) {
    vector<string> out; string cur;
    for (char c : s) { if (c == d) { out.push_back(cur); cur.clear(); } else cur += c; }
    out.push_back(cur);
    return out;
}
bool parseInt(const string& s, int& out) {
    string t = trim(s);
    if (t.empty() || t.size() > 9) return false;
    size_t i = (t[0] == '-' || t[0] == '+') ? 1 : 0;
    if (i == t.size()) return false;
    for (size_t k = i; k < t.size(); ++k) if (!isdigit((unsigned char)t[k])) return false;
    out = stoi(t);
    return true;
}
void validateText(const string& field, const string& s, size_t maxLen, bool mandatory = true) {
    if (mandatory && s.empty()) throw AppException(field + " is mandatory and cannot be blank");
    if (s.size() > maxLen) throw AppException(field + " is too long (max " + to_string(maxLen) + " characters)");
    for (char c : s)
        if (c == '|' || iscntrl((unsigned char)c))
            throw AppException(field + " contains an invalid character ('|' or control character)");
}

// ----------------------------------------------------------------------------
//  Date and time structures with operator overloading
// ----------------------------------------------------------------------------
struct Date {
    int d, m, y;
    Date(int dd = 1, int mm = 1, int yy = 2000) : d(dd), m(mm), y(yy) {}
    bool valid() const { return y >= 2000 && y <= 2100 && m >= 1 && m <= 12 && d >= 1 && d <= daysInMonth(y, m); }
    int key() const { return y * 10000 + m * 100 + d; }
    bool operator<(const Date& o) const { return key() < o.key(); }
    bool operator==(const Date& o) const { return key() == o.key(); }
    bool operator<=(const Date& o) const { return key() <= o.key(); }
    string str() const { char b[16]; snprintf(b, sizeof b, "%02d-%02d-%04d", d, m, y); return b; }
};
ostream& operator<<(ostream& os, const Date& d) { return os << d.str(); }

Date today() {
    time_t t = time(nullptr);
    tm* lt = localtime(&t);
    return Date(lt->tm_mday, lt->tm_mon + 1, lt->tm_year + 1900);
}

string minutesStr(int total) { char b[24]; snprintf(b, sizeof b, "%02d:%02d", total / 60, total % 60); return b; }

struct TimeOfDay {
    int h, mn;
    TimeOfDay(int hh = 0, int mm = 0) : h(hh), mn(mm) {}
    bool valid() const { return h >= 0 && h <= 23 && mn >= 0 && mn <= 59; }
    int minutes() const { return h * 60 + mn; }
    string str() const { return minutesStr(minutes()); }
};

bool parseDate(const string& s, Date& out) {
    int dd, mm, yy, n = 0;
    if (sscanf(s.c_str(), "%d-%d-%d%n", &dd, &mm, &yy, &n) != 3 || n != (int)s.size()) return false;
    Date t(dd, mm, yy);
    if (!t.valid()) return false;
    out = t;
    return true;
}
bool parseTime(const string& s, TimeOfDay& out) {
    int hh, mm, n = 0;
    if (sscanf(s.c_str(), "%d:%d%n", &hh, &mm, &n) != 2 || n != (int)s.size()) return false;
    TimeOfDay t(hh, mm);
    if (!t.valid()) return false;
    out = t;
    return true;
}
// ----------------------------------------------------------------------------
//  Console input helpers (re-prompt on malformed input)
// ----------------------------------------------------------------------------
string readLine(const string& prompt) {
    cout << prompt;
    string s;
    if (!getline(cin, s)) throw InputEnded();
    return trim(s);
}
string readRequired(const string& prompt) {
    for (;;) {
        string s = readLine(prompt);
        if (!s.empty()) return s;
        cout << "  ! This field is mandatory.\n";
    }
}
int readInt(const string& prompt, int lo, int hi) {
    for (;;) {
        int v;
        if (!parseInt(readLine(prompt), v)) { cout << "  ! Please enter a whole number.\n"; continue; }
        if (v < lo || v > hi) { cout << "  ! Value must be between " << lo << " and " << hi << ".\n"; continue; }
        return v;
    }
}
Date readDate(const string& prompt) {
    for (;;) {
        Date d;
        if (parseDate(readLine(prompt + " (DD-MM-YYYY): "), d)) return d;
        cout << "  ! Invalid date. Use DD-MM-YYYY with a real calendar date (years 2000-2100).\n";
    }
}
TimeOfDay readTime(const string& prompt) {
    for (;;) {
        TimeOfDay t;
        if (parseTime(readLine(prompt + " (HH:MM, 24-hour): "), t)) return t;
        cout << "  ! Invalid time. Use HH:MM, e.g. 09:30 or 14:00.\n";
    }
}

// ----------------------------------------------------------------------------
//  Record  - abstract base class (abstraction)
// ----------------------------------------------------------------------------
class Record {
protected:
    int id;
public:
    explicit Record(int i = 0) : id(i) {}
    virtual ~Record() {}
    int getId() const { return id; }
    virtual string toText() const = 0;
    virtual void display() const = 0;
};

// ----------------------------------------------------------------------------
//  Venue
// ----------------------------------------------------------------------------
class Venue : public Record {
    string name;
    int capacity;
    string facilities;
    static int count;
public:
    Venue() : Record(0), name(""), capacity(0), facilities("") { ++count; }
    Venue(int i, const string& n, int c, const string& f) : Record(i), name(n), capacity(c), facilities(f) { ++count; }
    Venue(const Venue& o) : Record(o.id), name(o.name), capacity(o.capacity), facilities(o.facilities) { ++count; }
    ~Venue() override { --count; }

    const string& getName() const { return name; }
    int getCapacity() const { return capacity; }
    const string& getFacilities() const { return facilities; }
    Venue& setName(const string& n) { this->name = n; return *this; }
    Venue& setCapacity(int c) { this->capacity = c; return *this; }
    Venue& setFacilities(const string& f) { this->facilities = f; return *this; }
    static int total() { return count; }

    string toText() const override { return to_string(id) + "|" + name + "|" + to_string(capacity) + "|" + facilities; }
    void display() const override {
        cout << "  Venue ID   : " << id << "\n  Name       : " << name << "\n  Capacity   : " << capacity
             << "\n  Facilities : " << (facilities.empty() ? "-" : facilities) << "\n";
    }
};
int Venue::count = 0;
// ----------------------------------------------------------------------------
//  Event hierarchy (inheritance, polymorphism, friend, static members)
// ----------------------------------------------------------------------------
enum class Participation { Individual = 0, Team = 1 };
enum class Status { Scheduled = 0, Cancelled = 1, Completed = 2 };

const char* const CATEGORIES[4] = {"Technical", "Cultural", "Sports", "Academic"};
string partStr(Participation p) { return p == Participation::Team ? "Team" : "Individual"; }
string statusStr(Status s) { return s == Status::Scheduled ? "Scheduled" : (s == Status::Cancelled ? "Cancelled" : "Completed"); }

class EventManager;

class Event : public Record {
    string title;
    Date date;
    TimeOfDay start;
    int duration;                 // minutes
    int venueId;
    int capacity;
    Date deadline;
    Participation part;
    int teamMax;                  // 1 for individual events
    Status status;
    static int live;

    friend class EventManager;                                 // controls status changes
    friend ostream& operator<<(ostream& os, const Event& e);   // table row printer
public:
    Event(int i = 0, const string& t = "", Date d = Date(), TimeOfDay s = TimeOfDay(), int dur = 60,
          int v = 0, int cap = 1, Date dl = Date(), Participation p = Participation::Individual, int tm = 1)
        : Record(i), title(t), date(d), start(s), duration(dur), venueId(v), capacity(cap),
          deadline(dl), part(p), teamMax(tm), status(Status::Scheduled) { ++live; }
    Event(const Event& o)
        : Record(o.id), title(o.title), date(o.date), start(o.start), duration(o.duration), venueId(o.venueId),
          capacity(o.capacity), deadline(o.deadline), part(o.part), teamMax(o.teamMax), status(o.status) { ++live; }
    ~Event() override { --live; }

    virtual int kind() const = 0;
    virtual int maxTeamLimit() const { return 10; }
    virtual Event* clone() const = 0;
    string category() const { return CATEGORIES[kind()]; }

    const string& getTitle() const { return title; }
    const Date& getDate() const { return date; }
    const TimeOfDay& getStart() const { return start; }
    int getDuration() const { return duration; }
    int endMinutes() const { return start.minutes() + duration; }
    int getVenueId() const { return venueId; }
    int getCapacity() const { return capacity; }
    const Date& getDeadline() const { return deadline; }
    Participation getPart() const { return part; }
    int getTeamMax() const { return teamMax; }
    Status getStatus() const { return status; }

    Event& setTitle(const string& t) { this->title = t; return *this; }
    Event& setDate(const Date& d) { this->date = d; return *this; }
    Event& setStart(const TimeOfDay& s) { this->start = s; return *this; }
    Event& setDuration(int d) { this->duration = d; return *this; }
    Event& setVenue(int v) { this->venueId = v; return *this; }
    Event& setCapacity(int c) { this->capacity = c; return *this; }
    Event& setDeadline(const Date& d) { this->deadline = d; return *this; }
    Event& setParticipation(Participation p, int tm) { this->part = p; this->teamMax = tm; return *this; }

    static int liveCount() { return live; }

    string toText() const override {
        ostringstream o;
        o << id << "|" << title << "|" << category() << "|" << date << "|" << start.str() << "|" << duration
          << "|" << venueId << "|" << capacity << "|" << deadline << "|" << partStr(part) << "|" << teamMax
          << "|" << statusStr(status);
        return o.str();
    }
    void display() const override {
        cout << "  Event ID       : " << id << "\n  Title          : " << title
             << "\n  Category       : " << category() << "\n  Date           : " << date
             << "\n  Time           : " << start.str() << " - " << minutesStr(endMinutes()) << " (" << duration << " min)"
             << "\n  Venue ID       : " << venueId << "\n  Capacity       : " << capacity
             << "\n  Reg. deadline  : " << deadline << "\n  Participation  : " << partStr(part)
             << (part == Participation::Team ? " (max " + to_string(teamMax) + " per team)" : string(""))
             << "\n  Status         : " << statusStr(status) << "\n";
    }

    void writeBinary(ostream& o) const;
    static Event* readBinary(istream& in);
};
int Event::live = 0;

class TechnicalEvent : public Event {
public:
    using Event::Event;
    int kind() const override { return 0; }
    Event* clone() const override { return new TechnicalEvent(*this); }
};
class CulturalEvent : public Event {
public:
    using Event::Event;
    int kind() const override { return 1; }
    Event* clone() const override { return new CulturalEvent(*this); }
};
class SportsEvent : public Event {
public:
    using Event::Event;
    int kind() const override { return 2; }
    int maxTeamLimit() const override { return 15; }   // e.g. cricket / football squads
    Event* clone() const override { return new SportsEvent(*this); }
};
class AcademicEvent : public Event {
public:
    using Event::Event;
    int kind() const override { return 3; }
    int maxTeamLimit() const override { return 5; }
    Event* clone() const override { return new AcademicEvent(*this); }
};

Event* makeEvent(int kind, int id, const string& t, Date d, TimeOfDay s, int dur, int v, int cap, Date dl,
                 Participation p, int tm) {
    switch (kind) {
        case 0: return new TechnicalEvent(id, t, d, s, dur, v, cap, dl, p, tm);
        case 1: return new CulturalEvent(id, t, d, s, dur, v, cap, dl, p, tm);
        case 2: return new SportsEvent(id, t, d, s, dur, v, cap, dl, p, tm);
        case 3: return new AcademicEvent(id, t, d, s, dur, v, cap, dl, p, tm);
        default: throw AppException("Unknown category code " + to_string(kind));
    }
}

ostream& operator<<(ostream& os, const Event& e) {
    os << left << setw(7) << e.id << setw(26) << fit(e.title, 25) << setw(11) << e.category() << setw(12) << e.date
       << setw(12) << (e.start.str() + "-" + minutesStr(e.endMinutes())) << setw(6) << e.venueId << setw(6) << e.capacity
       << setw(12) << e.deadline << setw(11) << partStr(e.part) << statusStr(e.status);
    return os;
}
// --- binary serialization (field by field) ---
static void putStr(ostream& o, const string& s) {
    int32_t n = (int32_t)s.size();
    putRaw(o, n);
    o.write(s.data(), n);
}
static string getStr(istream& in) {
    int32_t n;
    getRaw(in, n);
    if (n < 0 || n > 1000) throw AppException("Data file is corrupt (bad string length)");
    string s((size_t)n, '\0');
    if (n > 0 && !in.read(&s[0], n)) throw AppException("Data file is truncated or corrupt");
    return s;
}
void Event::writeBinary(ostream& o) const {
    int32_t v[] = {id, kind(), date.d, date.m, date.y, start.h, start.mn, duration, venueId, capacity,
                   deadline.d, deadline.m, deadline.y, (int32_t)part, teamMax, (int32_t)status};
    putStr(o, title);
    for (int32_t x : v) putRaw(o, x);
}
Event* Event::readBinary(istream& in) {
    string title = getStr(in);
    int32_t f[16];
    for (int i = 0; i < 16; ++i) getRaw(in, f[i]);
    if (f[13] < 0 || f[13] > 1 || f[15] < 0 || f[15] > 2) throw AppException("Data file is corrupt (bad enum value)");
    unique_ptr<Event> e(makeEvent(f[1], f[0], title, Date(f[2], f[3], f[4]), TimeOfDay(f[5], f[6]), f[7], f[8], f[9],
                                  Date(f[10], f[11], f[12]), (Participation)f[13], f[14]));
    e->status = (Status)f[15];
    return e.release();
}

// ----------------------------------------------------------------------------
//  Function-pointer based filters and statistics
// ----------------------------------------------------------------------------
typedef bool (*FilterFn)(const Event&, const string&);
bool fCategory(const Event& e, const string& k) { return lower(e.category()) == lower(k); }
bool fStatus(const Event& e, const string& k) { return lower(statusStr(e.getStatus())) == lower(k); }
bool fVenue(const Event& e, const string& k) { return toStr(e.getVenueId()) == k; }
bool fMonth(const Event& e, const string& k) {            // k = MM-YYYY
    char b[16]; snprintf(b, sizeof b, "%02d-%04d", e.getDate().m, e.getDate().y);
    return k == b;
}
bool fParticipation(const Event& e, const string& k) { return lower(partStr(e.getPart())) == lower(k); }

typedef int (*StatFn)(const int*, int);
int sumFn(const int* a, int n) { int s = 0; for (const int* p = a; p < a + n; ++p) s += *p; return s; }
int maxFn(const int* a, int n) { int m = *a; for (const int* p = a + 1; p < a + n; ++p) if (*p > m) m = *p; return m; }
int minFn(const int* a, int n) { int m = *a; for (const int* p = a + 1; p < a + n; ++p) if (*p < m) m = *p; return m; }
// ----------------------------------------------------------------------------
//  EventManager - all business rules live here
// ----------------------------------------------------------------------------
class EventManager {
public:
    enum Mode { NewEvent, Modify, Loaded };
private:
    vector<Venue*> venues;
    vector<Event*> events;          // always kept sorted by event ID
    stack<int> undoIds;             // IDs of events created this session (for undo)
    static constexpr const char* VENUE_FILE = "venues.txt";
    static constexpr const char* EVENT_FILE = "events.dat";
    static constexpr const char* TEXT_FILE = "events.txt";

    int findEventRec(int id, int lo, int hi) const {            // recursive binary search
        if (lo > hi) return -1;
        int mid = lo + (hi - lo) / 2;
        int mv = events[mid]->getId();
        if (mv == id) return mid;
        return id < mv ? findEventRec(id, lo, mid - 1) : findEventRec(id, mid + 1, hi);
    }
    static void sortById(vector<Event*>& v) {
        sort(v.begin(), v.end(), [](Event* a, Event* b) { return a->getId() < b->getId(); });
    }
    static void clearAll(vector<Venue*>& v, vector<Event*>& e) {
        for (Venue* x : v) delete x;
        for (Event* x : e) delete x;
        v.clear(); e.clear();
    }
public:
    EventManager() {}
    EventManager(const EventManager&) = delete;
    EventManager& operator=(const EventManager&) = delete;
    ~EventManager() { clearAll(venues, events); }

    const vector<Venue*>& allVenues() const { return venues; }
    const vector<Event*>& allEvents() const { return events; }

    // ---------------- venues ----------------
    Venue* findVenue(int id) const {
        auto it = find_if(venues.begin(), venues.end(), [id](Venue* v) { return v->getId() == id; });
        return it == venues.end() ? nullptr : *it;
    }
    Venue* getVenue(int id) const {
        Venue* v = findVenue(id);
        if (!v) throw AppException("Venue ID " + to_string(id) + " not found");
        return v;
    }
    void validateVenueFields(const string& name, int cap, const string& fac, int ignoreId) const {
        validateText("Venue name", name, 40);
        validateText("Facilities", fac, 80, false);
        requireRange("Venue capacity", cap, 1, 10000);
        for (Venue* v : venues)
            if (v->getId() != ignoreId && lower(v->getName()) == lower(name))
                throw AppException("A venue named '" + name + "' already exists (ID " + to_string(v->getId()) + ")");
    }
    void addVenue(int id, const string& name, int cap, const string& fac) {
        requireRange("Venue ID", id, 1, 9999);
        if (findVenue(id)) throw AppException("Venue ID " + to_string(id) + " already exists");
        validateVenueFields(name, cap, fac, 0);
        venues.push_back(new Venue(id, name, cap, fac));
        sort(venues.begin(), venues.end(), [](Venue* a, Venue* b) { return a->getId() < b->getId(); });
    }
    void updateVenue(int id, const string& name, int cap, const string& fac) {
        Venue* v = getVenue(id);
        validateVenueFields(name, cap, fac, id);
        for (Event* e : events)
            if (e->getVenueId() == id && e->getStatus() == Status::Scheduled && e->getCapacity() > cap)
                throw AppException("Cannot reduce capacity to " + to_string(cap) + ": scheduled event " +
                                   to_string(e->getId()) + " needs " + to_string(e->getCapacity()) + " seats");
        v->setName(name).setCapacity(cap).setFacilities(fac);
    }
    void removeVenue(int id) {
        Venue* v = getVenue(id);
        for (Event* e : events)
            if (e->getVenueId() == id)
                throw AppException("Venue is used by event " + to_string(e->getId()) + "; remove or move those events first");
        venues.erase(find(venues.begin(), venues.end(), v));
        delete v;
    }

    // ---------------- events: lookup ----------------
    Event* findEvent(int id) const {                       // overload 1: by ID
        int i = findEventRec(id, 0, (int)events.size() - 1);
        return i < 0 ? nullptr : events[i];
    }
    vector<Event*> findEvent(const string& fragment) const {   // overload 2: by title text
        vector<Event*> out;
        string f = lower(fragment);
        for (Event* e : events) if (lower(e->getTitle()).find(f) != string::npos) out.push_back(e);
        return out;
    }
    Event* getEvent(int id) const {
        Event* e = findEvent(id);
        if (!e) throw AppException("Event ID " + to_string(id) + " not found");
        return e;
    }

    // Returns the scheduled event that clashes with the proposed slot (or nullptr).
    Event* conflictFor(int venueId, const Date& d, int startMin, int dur, int ignoreId) const {
        int endMin = startMin + dur;
        for (Event* e : events) {
            if (e->getId() == ignoreId || e->getVenueId() != venueId) continue;
            if (e->getStatus() != Status::Scheduled || !(e->getDate() == d)) continue;
            if (startMin < e->endMinutes() && e->getStart().minutes() < endMin) return e;   // back-to-back is allowed
        }
        return nullptr;
    }
void validateEvent(const Event& e, Mode m) const {
        requireRange("Event ID", e.getId(), 1, 99999);
        validateText("Event title", e.getTitle(), 60);
        Venue* v = findVenue(e.getVenueId());
        if (!v) throw AppException("Venue ID " + to_string(e.getVenueId()) + " does not exist");
        requireRange("Event capacity", e.getCapacity(), 1, v->getCapacity());
        if (!e.getDate().valid()) throw AppException("Event date is not a valid calendar date");
        if (!e.getDeadline().valid()) throw AppException("Registration deadline is not a valid calendar date");
        if (!e.getStart().valid()) throw AppException("Start time is invalid");
        requireRange("Duration (minutes)", e.getDuration(), 15, 720);
        if (e.endMinutes() > 1440) throw AppException("Event must finish before midnight (start + duration exceeds 24:00)");
        if (e.getDate() < e.getDeadline()) throw AppException("Registration deadline cannot be after the event date");
        if (m != Loaded) {
            Date t = today();
            if (e.getDate() < t) throw AppException("Event date " + e.getDate().str() + " is in the past");
            if (m == NewEvent && e.getDeadline() < t) throw AppException("Registration deadline is already in the past");
        }
        if (e.getPart() == Participation::Individual) {
            if (e.getTeamMax() != 1) throw AppException("Individual events must have team size 1");
        } else {
            requireRange("Team size", e.getTeamMax(), 2, e.maxTeamLimit());
        }
        if (e.getStatus() == Status::Scheduled) {
            Event* c = conflictFor(e.getVenueId(), e.getDate(), e.getStart().minutes(), e.getDuration(), e.getId());
            if (c)
                throw AppException("Venue clash with event " + to_string(c->getId()) + " '" + c->getTitle() + "' (" +
                                   c->getStart().str() + "-" + minutesStr(c->endMinutes()) + ") on " + c->getDate().str());
        }
    }

    // Takes ownership of e (deleted automatically on failure).
    void addEvent(Event* e) {
        unique_ptr<Event> guard(e);
        if (findEvent(e->getId())) throw AppException("Event ID " + to_string(e->getId()) + " already exists");
        validateEvent(*e, NewEvent);
        auto it = lower_bound(events.begin(), events.end(), e,
                              [](Event* a, Event* b) { return a->getId() < b->getId(); });
        events.insert(it, e);
        guard.release();
        undoIds.push(e->getId());
    }
    // Takes ownership of replacement (same ID as an existing event).
    void replaceEvent(Event* replacement) {
        unique_ptr<Event> guard(replacement);
        int idx = findEventRec(replacement->getId(), 0, (int)events.size() - 1);
        if (idx < 0) throw AppException("Event ID " + to_string(replacement->getId()) + " not found");
        validateEvent(*replacement, Modify);
        delete events[idx];
        events[idx] = guard.release();
    }
    void changeStatus(int id, Status ns) {
        Event* e = getEvent(id);
        if (e->status != Status::Scheduled)
            throw AppException("Event is already " + statusStr(e->status) + "; no further status change is allowed");
        if (ns == Status::Scheduled) throw AppException("An event cannot be moved back to Scheduled");
        if (ns == Status::Completed && today() < e->getDate())
            throw AppException("Cannot mark a future event (" + e->getDate().str() + ") as Completed");
        e->status = ns;
    }
    void removeEvent(int id) {
        Event* e = getEvent(id);
        events.erase(find(events.begin(), events.end(), e));
        delete e;
    }
    string undoLastCreate() {
        while (!undoIds.empty()) {
            int id = undoIds.top(); undoIds.pop();
            Event* e = findEvent(id);
            if (e) { string t = e->getTitle(); removeEvent(id); return "Removed event " + to_string(id) + " '" + t + "'"; }
        }
        throw AppException("Nothing to undo");
    }
// ---------------- persistence ----------------
    void saveAll() const {
        ofstream vf(VENUE_FILE);
        if (!vf) throw AppException(string("Cannot open ") + VENUE_FILE + " for writing");
        for (Venue* v : venues) vf << v->toText() << "\n";
        if (!vf) throw AppException(string("Write failed for ") + VENUE_FILE);

        ofstream ef(EVENT_FILE, ios::binary);
        if (!ef) throw AppException(string("Cannot open ") + EVENT_FILE + " for writing");
        ef.write("EVT1", 4);
        putRaw(ef, (int32_t)events.size());
        for (Event* e : events) e->writeBinary(ef);
        if (!ef) throw AppException(string("Write failed for ") + EVENT_FILE);

        ofstream tf(TEXT_FILE);
        if (!tf) throw AppException(string("Cannot open ") + TEXT_FILE + " for writing");
        tf << "id|title|category|date|start|duration|venue|capacity|deadline|participation|team|status\n";
        for (Event* e : events) tf << e->toText() << "\n";
    }

    // startup=true: missing files are not an error (first run).
    void loadAll(bool startup) {
        ifstream vf(VENUE_FILE);
        ifstream ef(EVENT_FILE, ios::binary);
        if (!vf && !ef) {
            if (startup) { cout << "No saved data found - starting with an empty system.\n"; return; }
            throw AppException(string("Data files (") + VENUE_FILE + ", " + EVENT_FILE + ") not found; nothing loaded");
        }
        vector<Venue*> tv; vector<Event*> te;
        bool committed = false;
        try {
            if (vf) {
                string line; int ln = 0; set<int> seen;
                while (getline(vf, line)) {
                    ++ln;
                    if (trim(line).empty()) continue;
                    vector<string> p = split(line, '|');
                    int id, cap;
                    if (p.size() != 4 || !parseInt(p[0], id) || !parseInt(p[2], cap))
                        throw AppException(string(VENUE_FILE) + ": malformed line " + to_string(ln));
                    if (!seen.insert(id).second) throw AppException(string(VENUE_FILE) + ": duplicate venue ID " + p[0]);
                    tv.push_back(new Venue(id, p[1], cap, p[3]));
                }
            }
            if (ef) {
                char magic[4];
                if (!ef.read(magic, 4) || string(magic, 4) != "EVT1") throw AppException(string(EVENT_FILE) + ": not a valid events file");
                int32_t n; getRaw(ef, n);
                if (n < 0 || n > 100000) throw AppException(string(EVENT_FILE) + ": bad record count");
                set<int> seen;
                for (int i = 0; i < n; ++i) {
                    Event* e = Event::readBinary(ef);
                    te.push_back(e);
                    if (!seen.insert(e->getId()).second) throw AppException("Duplicate event ID " + to_string(e->getId()) + " in " + EVENT_FILE);
                }
            }
            // validate the loaded data as a whole, then commit (swap in)
            vector<Venue*> oldV = venues; vector<Event*> oldE = events;
            venues = tv; events = te;
            sort(venues.begin(), venues.end(), [](Venue* a, Venue* b) { return a->getId() < b->getId(); });
            sortById(events);
            try {
                for (Venue* v : venues) validateVenueFields(v->getName(), v->getCapacity(), v->getFacilities(), v->getId());
                for (Event* e : events) validateEvent(*e, Loaded);
            } catch (...) {
                venues = oldV; events = oldE;
                throw;
            }
            committed = true;
            clearAll(oldV, oldE);
            while (!undoIds.empty()) undoIds.pop();
        } catch (...) {
            if (!committed) clearAll(tv, te);   // nothing was adopted: free what we built
            throw;
        }
        cout << "Loaded " << venues.size() << " venue(s) and " << events.size() << " event(s).\n";
    }
};
// ----------------------------------------------------------------------------
//  Display helpers
// ----------------------------------------------------------------------------
void printEventHeader() {
    cout << left << setw(7) << "ID" << setw(26) << "Title" << setw(11) << "Category" << setw(12) << "Date"
         << setw(12) << "Time" << setw(6) << "Venue" << setw(6) << "Cap" << setw(12) << "Reg.By"
         << setw(11) << "Type" << "Status\n" << string(113, '-') << "\n";
}
void listEvents(const vector<Event*>& v, const string& title = "Events") {
    cout << "\n== " << title << " ==\n";
    if (v.empty()) { cout << "No matching events found.\n"; return; }
    printEventHeader();
    for (const Event* e : v) cout << *e << "\n";
    cout << v.size() << " event(s).\n";
}
void listVenues(const EventManager& m) {
    cout << "\n== Venues ==\n";
    if (m.allVenues().empty()) { cout << "No venues registered yet.\n"; return; }
    cout << left << setw(7) << "ID" << setw(32) << "Name" << setw(10) << "Capacity" << "Facilities\n" << string(75, '-') << "\n";
    for (const Venue* v : m.allVenues())
        cout << left << setw(7) << v->getId() << setw(32) << fit(v->getName(), 31) << setw(10) << v->getCapacity()
             << (v->getFacilities().empty() ? "-" : v->getFacilities()) << "\n";
}
void showEventDetail(const EventManager& m, const Event& e) {
    e.display();
    Venue* v = m.findVenue(e.getVenueId());
    cout << "  Venue          : " << (v ? v->getName() : string("(unknown)")) << "\n";
}

// ----------------------------------------------------------------------------
//  Menu actions
// ----------------------------------------------------------------------------
void uiAddVenue(EventManager& m) {
    cout << "\n-- Add venue --\n";
    int id = readInt("Venue ID (1-9999): ", 1, 9999);
    if (m.findVenue(id)) throw AppException("Venue ID " + to_string(id) + " already exists");
    string name = readRequired("Venue name: ");
    int cap = readInt("Seating capacity (1-10000): ", 1, 10000);
    string fac = readLine("Facilities (optional, e.g. Projector, AC, Mic): ");
    m.addVenue(id, name, cap, fac);
    cout << "Venue " << id << " added.\n";
}
void uiUpdateVenue(EventManager& m) {
    cout << "\n-- Update venue --\n";
    int id = readInt("Venue ID to update: ", 1, 9999);
    Venue* v = m.getVenue(id);
    v->display();
    cout << "(press Enter to keep the current value)\n";
    string name = readLine("New name: ");
    string cs = readLine("New capacity: ");
    string fac = readLine("New facilities ('-' to clear): ");
    int cap = v->getCapacity();
    if (!cs.empty() && !parseInt(cs, cap)) throw AppException("Capacity must be a whole number");
    m.updateVenue(id, name.empty() ? v->getName() : name, cap,
                  fac.empty() ? v->getFacilities() : (fac == "-" ? string("") : fac));
    cout << "Venue updated.\n";
}
void uiDeleteVenue(EventManager& m) {
    cout << "\n-- Delete venue --\n";
    int id = readInt("Venue ID to delete: ", 1, 9999);
    m.getVenue(id)->display();
    if (lower(readLine("Delete this venue? (y/n): ")) != "y") { cout << "Cancelled.\n"; return; }
    m.removeVenue(id);
    cout << "Venue deleted.\n";
}

void uiCreateEvent(EventManager& m) {
    cout << "\n-- Create event --\n";
    if (m.allVenues().empty()) throw AppException("Register at least one venue before creating events");
    int id = readInt("Event ID (1-99999): ", 1, 99999);
    if (m.findEvent(id)) throw AppException("Event ID " + to_string(id) + " already exists");
    string title = readRequired("Title: ");
    cout << "Category: 1.Technical 2.Cultural 3.Sports 4.Academic\n";
    int kind = readInt("Choose category (1-4): ", 1, 4) - 1;
    Date d = readDate("Event date");
    TimeOfDay s = readTime("Start time");
    int dur = readInt("Duration in minutes (15-720): ", 15, 720);
    listVenues(m);
    int vid = readInt("Venue ID: ", 1, 9999);
    int cap = readInt("Event capacity (seats): ", 1, 10000);
    Date dl = readDate("Registration deadline");
    cout << "Participation: 1.Individual 2.Team\n";
    Participation p = readInt("Choose (1-2): ", 1, 2) == 2 ? Participation::Team : Participation::Individual;
    int tm = 1;
    if (p == Participation::Team) tm = readInt("Maximum team size (2-15): ", 2, 15);
    m.addEvent(makeEvent(kind, id, title, d, s, dur, vid, cap, dl, p, tm));
    cout << "Event " << id << " created.\n";
}

void uiViewEvents(EventManager& m) {
    cout << "\nSort by: 1.ID  2.Date & time  3.Title  4.Capacity (largest first)\n";
    int c = readInt("Choose (1-4): ", 1, 4);
    vector<Event*> v = m.allEvents();
    switch (c) {
        case 1: break;
        case 2: sort(v.begin(), v.end(), [](Event* a, Event* b) {
                    if (!(a->getDate() == b->getDate())) return a->getDate() < b->getDate();
                    return a->getStart().minutes() < b->getStart().minutes(); }); break;
        case 3: sort(v.begin(), v.end(), [](Event* a, Event* b) { return lower(a->getTitle()) < lower(b->getTitle()); }); break;
        default: sort(v.begin(), v.end(), [](Event* a, Event* b) { return a->getCapacity() > b->getCapacity(); }); break;
    }
    listEvents(v, "All events");
}
void uiSearch(EventManager& m) {
    cout << "\nSearch by: 1.Event ID  2.Title text\n";
    if (readInt("Choose (1-2): ", 1, 2) == 1) {
        Event* e = m.findEvent(readInt("Event ID: ", 1, 99999));
        if (!e) { cout << "Not found: no event with that ID.\n"; return; }
        showEventDetail(m, *e);
    } else {
        vector<Event*> r = m.findEvent(readRequired("Title contains: "));
        if (r.empty()) cout << "Not found: no event title matches.\n"; else listEvents(r, "Search results");
    }
}
void uiModify(EventManager& m) {
    cout << "\n-- Modify event --\n";
    Event* e = m.getEvent(readInt("Event ID to modify: ", 1, 99999));
    if (e->getStatus() != Status::Scheduled) throw AppException("Only Scheduled events can be modified");
    showEventDetail(m, *e);
    cout << "(press Enter to keep the current value; category cannot be changed)\n";
    unique_ptr<Event> t(e->clone());            // work on a copy so a failed edit changes nothing
    {
        string s;
        if (!(s = readLine("Title: ")).empty()) t->setTitle(s);
        if (!(s = readLine("Date (DD-MM-YYYY): ")).empty()) { Date d; if (!parseDate(s, d)) throw AppException("Invalid date"); t->setDate(d); }
        if (!(s = readLine("Start time (HH:MM): ")).empty()) { TimeOfDay x; if (!parseTime(s, x)) throw AppException("Invalid time"); t->setStart(x); }
        if (!(s = readLine("Duration (min): ")).empty()) { int n; if (!parseInt(s, n)) throw AppException("Duration must be a whole number"); t->setDuration(n); }
        if (!(s = readLine("Venue ID: ")).empty()) { int n; if (!parseInt(s, n)) throw AppException("Venue ID must be a whole number"); t->setVenue(n); }
        if (!(s = readLine("Capacity: ")).empty()) { int n; if (!parseInt(s, n)) throw AppException("Capacity must be a whole number"); t->setCapacity(n); }
        if (!(s = readLine("Registration deadline (DD-MM-YYYY): ")).empty()) { Date d; if (!parseDate(s, d)) throw AppException("Invalid date"); t->setDeadline(d); }
        if (!(s = readLine("Participation (1=Individual, 2=Team): ")).empty()) {
            int n; if (!parseInt(s, n) || n < 1 || n > 2) throw AppException("Participation must be 1 or 2");
            if (n == 1) t->setParticipation(Participation::Individual, 1);
            else {
                int tm; if (!parseInt(readLine("Maximum team size: "), tm)) throw AppException("Team size must be a whole number");
                t->setParticipation(Participation::Team, tm);
            }
        }
        m.replaceEvent(t.release());            // manager takes ownership
    }
    cout << "Event updated.\n";
}
void uiStatus(EventManager& m) {
    cout << "\n-- Change event status --\n";
    int id = readInt("Event ID: ", 1, 99999);
    m.getEvent(id);
    cout << "1.Cancel  2.Mark completed\n";
    int c = readInt("Choose (1-2): ", 1, 2);
    m.changeStatus(id, c == 1 ? Status::Cancelled : Status::Completed);
    cout << "Status updated.\n";
}
void uiDeleteEvent(EventManager& m) {
    cout << "\n-- Delete event --\n";
    int id = readInt("Event ID to delete: ", 1, 99999);
    showEventDetail(m, *m.getEvent(id));
    if (lower(readLine("Delete this event permanently? (y/n): ")) != "y") { cout << "Cancelled.\n"; return; }
    m.removeEvent(id);
    cout << "Event deleted.\n";
}
void uiFilter(EventManager& m) {
    cout << "\nFilter by: 1.Category 2.Status 3.Venue ID 4.Month (MM-YYYY) 5.Participation type\n";
    int c = readInt("Choose (1-5): ", 1, 5);
    FilterFn fn = nullptr; string key, label;
    switch (c) {
        case 1: fn = fCategory; label = "category"; key = readRequired("Category (Technical/Cultural/Sports/Academic): "); break;
        case 2: fn = fStatus; label = "status"; key = readRequired("Status (Scheduled/Cancelled/Completed): "); break;
        case 3: fn = fVenue; label = "venue"; key = toStr(readInt("Venue ID: ", 1, 9999)); break;
        case 4: fn = fMonth; label = "month"; key = readRequired("Month (MM-YYYY): "); break;
        default: fn = fParticipation; label = "participation"; key = readRequired("Individual or Team: "); break;
    }
    vector<Event*> r;
    for (Event* e : m.allEvents()) if (fn(*e, key)) r.push_back(e);
    listEvents(r, "Filter: " + label + " = " + key);
}
void uiSchedule(EventManager& m) {
    cout << "\n-- Venue schedule and free slots --\n";
    int vid = readInt("Venue ID: ", 1, 9999);
    Venue* v = m.getVenue(vid);
    Date d = readDate("Date");
    vector<Event*> day;
    for (Event* e : m.allEvents())
        if (e->getVenueId() == vid && e->getStatus() == Status::Scheduled && e->getDate() == d) day.push_back(e);
    sort(day.begin(), day.end(), [](Event* a, Event* b) { return a->getStart().minutes() < b->getStart().minutes(); });
    cout << "\n" << v->getName() << " on " << d << ":\n";
    int cursor = 0;
    if (day.empty()) cout << "  No events booked - free all day (00:00-24:00).\n";
    for (Event* e : day) {
        if (e->getStart().minutes() > cursor)
            cout << "  FREE   " << minutesStr(cursor) << " - " << minutesStr(e->getStart().minutes()) << "\n";
        cout << "  BOOKED " << e->getStart().str() << " - " << minutesStr(e->endMinutes()) << "  #" << e->getId()
             << " " << e->getTitle() << "\n";
        cursor = max(cursor, e->endMinutes());
    }
    if (!day.empty() && cursor < 1440) cout << "  FREE   " << minutesStr(cursor) << " - 24:00\n";
}
void uiReports(EventManager& m) {
    cout << "\nReports: 1.Venue utilization  2.Category x month grid  3.Capacity statistics\n";
    int c = readInt("Choose (1-3): ", 1, 3);
    const vector<Event*>& all = m.allEvents();
    if (c == 1) {
        Counter<string> byCat; Counter<int> byVenue;
        int scheduled = (int)count_if(all.begin(), all.end(), [](Event* e) { return e->getStatus() == Status::Scheduled; });
        for (Event* e : all) { byCat.add(e->category()); byVenue.add(e->getVenueId()); }
        cout << "\n== Venue utilization (scheduled events only) ==\n";
        cout << left << setw(7) << "ID" << setw(28) << "Venue" << setw(9) << "Events" << setw(12) << "Seats used" << "Avg fill of venue\n"
             << string(70, '-') << "\n";
        for (Venue* v : m.allVenues()) {
            int n = 0, seats = 0;
            for (Event* e : all) if (e->getVenueId() == v->getId() && e->getStatus() == Status::Scheduled) { ++n; seats += e->getCapacity(); }
            cout << left << setw(7) << v->getId() << setw(28) << fit(v->getName(), 27) << setw(9) << n << setw(12) << seats;
            if (n) cout << fixed << setprecision(1) << (100.0 * seats / n / v->getCapacity()) << "%\n"; else cout << "-\n";
        }
        cout << "\nTotal events: " << all.size() << " (scheduled " << scheduled << "), venues: " << Venue::total()
             << ", events in memory: " << Event::liveCount() << "\nEvents per category:";
        for (auto& kv : byCat.all()) cout << "  " << kv.first << "=" << kv.second;
        cout << "\n";
    } else if (c == 2) {
        int year = readInt("Year (2000-2100): ", 2000, 2100);
        int grid[4][12] = {};
        for (Event* e : all) if (e->getStatus() != Status::Cancelled && e->getDate().y == year) ++grid[e->kind()][e->getDate().m - 1];
        static const char* mon[12] = {"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
        cout << "\n== Events per category per month, " << year << " (excluding cancelled) ==\n" << left << setw(11) << "";
        for (int i = 0; i < 12; ++i) cout << setw(5) << mon[i];
        cout << "\n";
        for (int r = 0; r < 4; ++r) { cout << setw(11) << CATEGORIES[r]; for (int i = 0; i < 12; ++i) cout << setw(5) << grid[r][i]; cout << "\n"; }
    } else {
        vector<Event*> sc;
        for (Event* e : all) if (e->getStatus() == Status::Scheduled) sc.push_back(e);
        if (sc.empty()) { cout << "No scheduled events - nothing to report.\n"; return; }
        int n = (int)sc.size();
        int* caps = new int[n];                      // dynamic array, filled through a pointer
        int* p = caps;
        for (Event* e : sc) *p++ = e->getCapacity();
        struct Row { const char* name; StatFn fn; };
        Row rows[] = {{"Total seats", sumFn}, {"Largest event", maxFn}, {"Smallest event", minFn}};
        cout << "\n== Capacity statistics over " << n << " scheduled event(s) ==\n";
        for (const Row& r : rows) cout << "  " << left << setw(16) << r.name << r.fn(caps, n) << "\n";
        cout << "  " << left << setw(16) << "Average" << fixed << setprecision(1) << (double)sumFn(caps, n) / n << "\n";
        auto big = max_element(sc.begin(), sc.end(), [](Event* a, Event* b) { return a->getCapacity() < b->getCapacity(); });
        cout << "  Biggest event is #" << (*big)->getId() << " '" << (*big)->getTitle() << "'\n";
        delete[] caps;
    }
}
// ----------------------------------------------------------------------------
//  Main menu
// ----------------------------------------------------------------------------
void printMenu() {
    cout << "\n=========== EVENT & VENUE MANAGEMENT ===========\n"
         << "  VENUES                     EVENTS\n"
         << "   1. Add venue               5. Create event\n"
         << "   2. List venues             6. View all events (sorted)\n"
         << "   3. Update venue            7. Search event\n"
         << "   4. Delete venue            8. Modify event\n"
         << "                              9. Cancel / complete event\n"
         << "  OTHER                      10. Delete event\n"
         << "  11. Filter events          14. Undo last created event\n"
         << "  12. Venue schedule         15. Save data\n"
         << "  13. Reports                16. Load data\n"
         << "   0. Save and exit\n"
         << "================================================\n";
}

int main() {
    EventManager mgr;
    try { mgr.loadAll(true); }
    catch (const AppException& e) { cout << "Startup load problem: " << e.what() << "\nStarting with an empty system.\n"; }

    try {
        for (;;) {
            printMenu();
            string line = readLine("Enter choice: ");
            int ch;
            if (!parseInt(line, ch) || ch < 0 || ch > 16) { cout << "Invalid menu selection '" << line << "'. Enter a number from 0 to 16.\n"; continue; }
            if (ch == 0) break;
            try {
                switch (ch) {
                    case 1: uiAddVenue(mgr); break;
                    case 2: listVenues(mgr); break;
                    case 3: uiUpdateVenue(mgr); break;
                    case 4: uiDeleteVenue(mgr); break;
                    case 5: uiCreateEvent(mgr); break;
                    case 6: uiViewEvents(mgr); break;
                    case 7: uiSearch(mgr); break;
                    case 8: uiModify(mgr); break;
                    case 9: uiStatus(mgr); break;
                    case 10: uiDeleteEvent(mgr); break;
                    case 11: uiFilter(mgr); break;
                    case 12: uiSchedule(mgr); break;
                    case 13: uiReports(mgr); break;
                    case 14: cout << mgr.undoLastCreate() << "\n"; break;
                    case 15: mgr.saveAll(); cout << "Data saved.\n"; break;
                    case 16: mgr.loadAll(false); break;
                }
            } catch (const InputEnded&) {
                throw;                                   // let the outer handler end the session
            } catch (const AppException& e) {
                cout << "  ERROR: " << e.what() << "\n";
            } catch (const exception& e) {
                cout << "  UNEXPECTED ERROR: " << e.what() << "\n";
            }
        }
    } catch (const InputEnded&) {
        cout << "\nInput ended.\n";
    }
    try { mgr.saveAll(); cout << "Data saved. Goodbye!\n"; }
    catch (const AppException& e) { cout << "Could not save data: " << e.what() << "\n"; }
    return 0;
}