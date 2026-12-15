#include <algorithm>
#include <array>
#include <cerrno>
#include <csignal>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <limits>
#include <map>
#include <sstream>
#include <string>
#include <thread>
#include <unordered_set>
#include <utility>
#include <vector>

#include <fcntl.h>
#include <gio/gio.h>
#include <gio/gunixfdlist.h>
#include <glib-unix.h>
#include <libudev.h>
#include <linux/input.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include "../src/InputBrokerProtocol.hpp"
#include "../src/KeyMap.hpp"

namespace {

constexpr const char* kBusName = "org.kurocat.Input1";
constexpr const char* kObjectPath = "/org/kurocat/Input1";
constexpr const char* kPolkitAction = "org.kurocat.input.acquire";
constexpr const char* kLogindName = "org.freedesktop.login1";

struct SessionInfo {
    std::string id;
    std::string path;
    std::string seat;
    uint32_t uid = 0;
    bool active = false;
    bool locked = true;
    bool remote = true;
    bool wayland = false;
};

struct DeviceState {
    int fd = -1;
    std::string syspath;
    std::unordered_set<PhysicalKey> keys;
    uint32_t mouseButtons = 0;
    bool dropped = false;
};

struct AcquireResult {
    class InputHelper* helper = nullptr;
    GDBusMethodInvocation* invocation = nullptr;
    int helperFd = -1;
    int clientFd = -1;
    std::string sender;
    std::string requestedSessionId;
    uint32_t uid = 0;
    uint32_t pid = 0;
    SessionInfo session;
    bool authorized = false;
    bool authorizationServiceUnavailable = false;
    std::string error;
};

class InputHelper {
public:
    ~InputHelper() {
        if (clientFd_ >= 0) close(clientFd_);
        closeDevices();
        for (std::thread& worker : workers_) {
            if (worker.joinable()) worker.join();
        }
        if (monitor_) udev_monitor_unref(monitor_);
        if (udev_) udev_unref(udev_);
        if (bus_) g_object_unref(bus_);
        if (loop_) g_main_loop_unref(loop_);
        if (introspection_) g_dbus_node_info_unref(introspection_);
    }

    bool run() {
        GError* error = nullptr;
        bus_ = g_bus_get_sync(G_BUS_TYPE_SYSTEM, nullptr, &error);
        if (!bus_) {
            printError("system bus unavailable", error);
            return false;
        }
        g_dbus_connection_set_exit_on_close(bus_, FALSE);

        introspection_ = g_dbus_node_info_new_for_xml(kIntrospectionXml, &error);
        if (!introspection_) {
            printError("invalid D-Bus interface description", error);
            return false;
        }
        static const GDBusInterfaceVTable vtable = {
            handleMethodCall,
            nullptr,
            nullptr,
            {0}
        };
        registrationId_ = g_dbus_connection_register_object(
            bus_, kObjectPath, introspection_->interfaces[0], &vtable, this, nullptr, &error);
        if (!registrationId_) {
            printError("failed to register input helper", error);
            return false;
        }

        nameOwnerId_ = g_dbus_connection_signal_subscribe(
            bus_, "org.freedesktop.DBus", "org.freedesktop.DBus", "NameOwnerChanged",
            "/org/freedesktop/DBus", nullptr, G_DBUS_SIGNAL_FLAGS_NONE,
            onNameOwnerChanged, this, nullptr);

        udev_ = udev_new();
        if (!udev_) {
            std::cerr << "kurocat-input-helper: udev initialization failed\n";
            return false;
        }
        monitor_ = udev_monitor_new_from_netlink(udev_, "udev");
        if (!monitor_ || udev_monitor_filter_add_match_subsystem_devtype(monitor_, "input", nullptr) < 0 ||
            udev_monitor_enable_receiving(monitor_) < 0) {
            std::cerr << "kurocat-input-helper: udev monitor initialization failed\n";
            return false;
        }
        udevSourceId_ = g_unix_fd_add(udev_monitor_get_fd(monitor_),
                                      static_cast<GIOCondition>(G_IO_IN | G_IO_ERR | G_IO_HUP),
                                      onUdevReady, this);

        loop_ = g_main_loop_new(nullptr, FALSE);
        idleSinceUs_ = g_get_monotonic_time();
        tickSourceId_ = g_timeout_add(16, onTick, this);
        g_unix_signal_add(SIGTERM, onSignal, this);
        g_unix_signal_add(SIGINT, onSignal, this);
        busOwnerId_ = g_bus_own_name_on_connection(bus_, kBusName, G_BUS_NAME_OWNER_FLAGS_NONE,
                                                   nullptr, nullptr, nullptr, nullptr);
        if (!busOwnerId_) {
            std::cerr << "kurocat-input-helper: failed to own system bus name\n";
            return false;
        }

        g_main_loop_run(loop_);
        if (registrationId_) g_dbus_connection_unregister_object(bus_, registrationId_);
        if (nameOwnerId_) g_dbus_connection_signal_unsubscribe(bus_, nameOwnerId_);
        if (sessionSignalId_) g_dbus_connection_signal_unsubscribe(bus_, sessionSignalId_);
        if (busOwnerId_) g_bus_unown_name(busOwnerId_);
        if (tickSourceId_) g_source_remove(tickSourceId_);
        if (udevSourceId_) g_source_remove(udevSourceId_);
        stopClient();
        for (std::thread& worker : workers_) {
            if (worker.joinable()) worker.join();
        }
        return true;
    }

    void beginAcquire(const std::string& sessionId, GDBusMethodInvocation* invocation) {
        if (clientFd_ >= 0) {
            g_dbus_method_invocation_return_dbus_error(invocation,
                "org.kurocat.Input1.Error.Busy", "Another KuroCat input session is already active.");
            return;
        }

        const char* sender = g_dbus_method_invocation_get_sender(invocation);
        if (!sender || sender[0] != ':') {
            g_dbus_method_invocation_return_dbus_error(invocation,
                "org.kurocat.Input1.Error.InvalidCaller", "A unique system-bus sender is required.");
            return;
        }
        if (sessionId.size() > 128) {
            g_dbus_method_invocation_return_dbus_error(invocation,
                "org.kurocat.Input1.Error.InvalidCaller", "The supplied logind session ID is invalid.");
            return;
        }

        auto* result = new AcquireResult();
        result->helper = this;
        result->invocation = G_DBUS_METHOD_INVOCATION(g_object_ref(invocation));
        result->sender = sender;
        result->requestedSessionId = sessionId;
        ++pendingAcquires_;
        GDBusConnection* bus = G_DBUS_CONNECTION(g_object_ref(bus_));
        workers_.emplace_back([result, bus]() {
            authorizeAndCreateChannel(result, bus);
            g_object_unref(bus);
            g_main_context_invoke(nullptr, completeAcquire, result);
        });
    }

private:
    static constexpr const char* kIntrospectionXml =
        "<node>"
        " <interface name='org.kurocat.Input1'>"
        "  <method name='Acquire'>"
        "   <arg name='session_id' type='s' direction='in'/>"
        "   <arg name='state_stream' type='h' direction='out'/>"
        "  </method>"
        " </interface>"
        "</node>";

    GDBusConnection* bus_ = nullptr;
    GDBusNodeInfo* introspection_ = nullptr;
    GMainLoop* loop_ = nullptr;
    struct udev* udev_ = nullptr;
    struct udev_monitor* monitor_ = nullptr;
    std::map<std::string, DeviceState> devices_;
    std::vector<std::thread> workers_;
    std::string sender_;
    std::string sessionId_;
    std::string sessionPath_;
    std::string seat_;
    uint32_t sessionUid_ = 0;
    int clientFd_ = -1;
    guint registrationId_ = 0;
    guint nameOwnerId_ = 0;
    guint sessionSignalId_ = 0;
    guint busOwnerId_ = 0;
    guint tickSourceId_ = 0;
    guint udevSourceId_ = 0;
    size_t pendingAcquires_ = 0;
    uint64_t previousKeys_[KUROCAT_INPUT_BROKER_KEY_WORDS] = {};
    uint32_t previousButtons_ = 0;
    int64_t relativeX_ = 0;
    int64_t relativeY_ = 0;
    gint64 lastSessionCheckUs_ = 0;
    gint64 lastSnapshotUs_ = 0;
    gint64 lastMotionFlushUs_ = 0;
    gint64 idleSinceUs_ = 0;
    bool sessionActive_ = false;

    static void handleMethodCall(GDBusConnection*, const gchar*, const gchar*, const gchar*,
                                 const gchar* method, GVariant* parameters, GDBusMethodInvocation* invocation,
                                 gpointer userData) {
        auto* self = static_cast<InputHelper*>(userData);
        if (std::strcmp(method, "Acquire") != 0) {
            g_dbus_method_invocation_return_dbus_error(invocation,
                "org.kurocat.Input1.Error.UnknownMethod", "Unknown input helper method.");
            return;
        }
        const gchar* sessionId = nullptr;
        g_variant_get(parameters, "(&s)", &sessionId);
        self->beginAcquire(sessionId ? sessionId : "", invocation);
    }

    static gboolean completeAcquire(gpointer userData) {
        auto* result = static_cast<AcquireResult*>(userData);
        InputHelper* self = result->helper;
        if (self->pendingAcquires_ > 0) --self->pendingAcquires_;
        if (!result->authorized || result->helperFd < 0 || result->clientFd < 0) {
            if (!result->error.empty()) {
                std::cerr << "kurocat-input-helper: Acquire rejected: " << result->error << '\n';
            }
            const char* name = (result->authorized || result->authorizationServiceUnavailable)
                ? "org.kurocat.Input1.Error.Unavailable"
                : "org.kurocat.Input1.Error.NotAuthorized";
            g_dbus_method_invocation_return_dbus_error(result->invocation, name,
                result->error.empty() ? "Input access was not authorized." : result->error.c_str());
            if (self->clientFd_ < 0 && self->pendingAcquires_ == 0) self->idleSinceUs_ = g_get_monotonic_time();
            cleanupAcquireResult(result);
            return G_SOURCE_REMOVE;
        }
        if (self->clientFd_ >= 0) {
            g_dbus_method_invocation_return_dbus_error(result->invocation,
                "org.kurocat.Input1.Error.Busy", "Another KuroCat input session is already active.");
            cleanupAcquireResult(result);
            return G_SOURCE_REMOVE;
        }

        uint32_t currentUid = 0;
        uint32_t currentPid = 0;
        SessionInfo currentSession;
        if (!getConnectionIdentity(self->bus_, result->sender, &currentUid, &currentPid) ||
            currentUid != result->uid || currentPid != result->pid ||
            !getSessionInfoById(self->bus_, result->session.id, &currentSession) ||
            !isSupportedSession(currentSession) || currentSession.uid != currentUid ||
            currentSession.id != result->session.id ||
            currentSession.path != result->session.path || currentSession.seat != result->session.seat) {
            std::cerr << "kurocat-input-helper: Acquire rejected: caller session changed before channel setup.\n";
            g_dbus_method_invocation_return_dbus_error(result->invocation,
                "org.kurocat.Input1.Error.NotAuthorized",
                "The requesting session is no longer active and unlocked.");
            if (self->pendingAcquires_ == 0) self->idleSinceUs_ = g_get_monotonic_time();
            cleanupAcquireResult(result);
            return G_SOURCE_REMOVE;
        }

        self->sender_ = result->sender;
        self->sessionId_ = currentSession.id;
        self->idleSinceUs_ = 0;
        self->sessionPath_ = currentSession.path;
        self->seat_ = currentSession.seat;
        self->sessionUid_ = currentSession.uid;
        self->clientFd_ = result->helperFd;
        result->helperFd = -1;
        self->clientSourceId_ = g_unix_fd_add(self->clientFd_,
                                               static_cast<GIOCondition>(G_IO_IN | G_IO_HUP | G_IO_ERR | G_IO_NVAL),
                                               onClientSocket, self);
        self->sessionSignalId_ = g_dbus_connection_signal_subscribe(
            self->bus_, "org.freedesktop.login1", "org.freedesktop.DBus.Properties", "PropertiesChanged",
            self->sessionPath_.c_str(), "org.freedesktop.login1.Session", G_DBUS_SIGNAL_FLAGS_NONE,
            onSessionPropertiesChanged, self, nullptr);
        self->sessionActive_ = true;
        self->refreshDevices();
        self->sendState(InputBrokerMessageType::State, true);
        self->lastSessionCheckUs_ = g_get_monotonic_time();

        GError* error = nullptr;
        GUnixFDList* fdList = g_unix_fd_list_new();
        int handle = g_unix_fd_list_append(fdList, result->clientFd, &error);
        if (handle < 0) {
            printError("failed to pass input state channel", error);
            g_dbus_method_invocation_return_dbus_error(result->invocation,
                "org.kurocat.Input1.Error.Unavailable", "Could not create the input state channel.");
            self->stopClient();
        } else {
            g_dbus_method_invocation_return_value_with_unix_fd_list(
                result->invocation, g_variant_new("(h)", handle), fdList);
        }
        g_object_unref(fdList);
        cleanupAcquireResult(result);
        return G_SOURCE_REMOVE;
    }

    static void cleanupAcquireResult(AcquireResult* result) {
        if (result->helperFd >= 0) close(result->helperFd);
        if (result->clientFd >= 0) close(result->clientFd);
        if (result->invocation) g_object_unref(result->invocation);
        delete result;
    }

    static void authorizeAndCreateChannel(AcquireResult* result, GDBusConnection* bus) {
        SessionInfo before;
        if (!getConnectionIdentity(bus, result->sender, &result->uid, &result->pid)) {
            result->error = "Could not identify the D-Bus caller.";
            return;
        }
        if (!getCallerSessionInfo(bus, result->pid, result->requestedSessionId, &before)) {
            result->error = "Could not resolve the caller to a logind session and seat.";
            return;
        }
        if (!isSupportedSession(before)) {
            result->error = "Caller session is not an active, unlocked, local Wayland session (active=" +
                std::string(before.active ? "yes" : "no") + ", locked=" +
                (before.locked ? "yes" : "no") + ", remote=" +
                (before.remote ? "yes" : "no") + ", wayland=" +
                (before.wayland ? "yes" : "no") + ", seat=" + before.seat + ").";
            return;
        }
        if (before.uid != result->uid) {
            result->error = "The caller UID does not match the logind session owner.";
            return;
        }

        bool authorized = false;
        bool challenge = false;
        std::string polkitError;
        uint64_t processStartTime = 0;
        if (!getProcessStartTime(result->pid, &processStartTime)) {
            result->error = "Could not determine the caller process start time for Polkit.";
            return;
        }
        if (!checkPolkitAuthorization(bus, result->uid, result->pid, processStartTime,
                                      &authorized, &challenge, &polkitError)) {
            result->authorizationServiceUnavailable = true;
            result->error = "Polkit CheckAuthorization call failed";
            if (!polkitError.empty()) result->error += ": " + polkitError;
            return;
        }
        if (!authorized) {
            result->error = challenge
                ? "Polkit returned an authentication challenge without authorization."
                : "Polkit denied input access without an authentication challenge.";
            return;
        }

        uint32_t uidAfter = 0;
        uint32_t pidAfter = 0;
        SessionInfo after;
        if (!getConnectionIdentity(bus, result->sender, &uidAfter, &pidAfter) ||
            uidAfter != result->uid || pidAfter != result->pid ||
            !getCallerSessionInfo(bus, pidAfter, result->requestedSessionId, &after) ||
            !isSupportedSession(after) || uidAfter != after.uid ||
            after.id != before.id || after.path != before.path || after.seat != before.seat) {
            result->error = "The requesting session changed during authorization.";
            return;
        }

        result->authorized = true;
        int fds[2] = {-1, -1};
        if (socketpair(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC | SOCK_NONBLOCK, 0, fds) < 0) {
            result->error = "Could not create the input state channel.";
            return;
        }
        result->helperFd = fds[0];
        result->clientFd = fds[1];
        result->session = after;
    }

    static bool getConnectionIdentity(GDBusConnection* bus, const std::string& sender,
                                      uint32_t* uid, uint32_t* pid) {
        GError* error = nullptr;
        GVariant* uidReply = g_dbus_connection_call_sync(
            bus, "org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus",
            "GetConnectionUnixUser", g_variant_new("(s)", sender.c_str()), G_VARIANT_TYPE("(u)"),
            G_DBUS_CALL_FLAGS_NONE, 3000, nullptr, &error);
        if (!uidReply) {
            g_clear_error(&error);
            return false;
        }
        g_variant_get(uidReply, "(u)", uid);
        g_variant_unref(uidReply);

        GVariant* pidReply = g_dbus_connection_call_sync(
            bus, "org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus",
            "GetConnectionUnixProcessID", g_variant_new("(s)", sender.c_str()), G_VARIANT_TYPE("(u)"),
            G_DBUS_CALL_FLAGS_NONE, 3000, nullptr, &error);
        if (!pidReply) {
            g_clear_error(&error);
            return false;
        }
        g_variant_get(pidReply, "(u)", pid);
        g_variant_unref(pidReply);
        return *uid != 0 && *pid != 0;
    }

    static bool getSessionInfoByPid(GDBusConnection* bus, uint32_t pid, SessionInfo* info) {
        GError* error = nullptr;
        GVariant* reply = g_dbus_connection_call_sync(
            bus, kLogindName, "/org/freedesktop/login1", "org.freedesktop.login1.Manager",
            "GetSessionByPID", g_variant_new("(u)", pid), G_VARIANT_TYPE("(o)"),
            G_DBUS_CALL_FLAGS_NONE, 3000, nullptr, &error);
        if (!reply) {
            g_clear_error(&error);
            return false;
        }
        const gchar* path = nullptr;
        g_variant_get(reply, "(&o)", &path);
        const std::string sessionPath = path ? path : "";
        g_variant_unref(reply);
        if (sessionPath.empty()) return false;
        return readSessionInfo(bus, sessionPath, info);
    }

    static bool getSessionInfoById(GDBusConnection* bus, const std::string& sessionId,
                                   SessionInfo* info) {
        if (sessionId.empty() || sessionId.size() > 128) return false;
        GError* error = nullptr;
        GVariant* reply = g_dbus_connection_call_sync(
            bus, kLogindName, "/org/freedesktop/login1", "org.freedesktop.login1.Manager",
            "GetSession", g_variant_new("(s)", sessionId.c_str()), G_VARIANT_TYPE("(o)"),
            G_DBUS_CALL_FLAGS_NONE, 3000, nullptr, &error);
        if (!reply) {
            g_clear_error(&error);
            return false;
        }
        const gchar* path = nullptr;
        g_variant_get(reply, "(&o)", &path);
        const std::string sessionPath = path ? path : "";
        g_variant_unref(reply);
        if (sessionPath.empty() || !readSessionInfo(bus, sessionPath, info)) return false;
        return info->id == sessionId;
    }

    static bool getCallerSessionInfo(GDBusConnection* bus, uint32_t pid,
                                     const std::string& requestedSessionId, SessionInfo* info) {
        SessionInfo byPid;
        if (getSessionInfoByPid(bus, pid, &byPid)) {
            if (!requestedSessionId.empty() && byPid.id != requestedSessionId) return false;
            *info = std::move(byPid);
            return true;
        }
        return getSessionInfoById(bus, requestedSessionId, info);
    }

    static bool readSessionInfo(GDBusConnection* bus, const std::string& sessionPath,
                                SessionInfo* info) {
        info->path = sessionPath;

        GError* error = nullptr;
        GVariant* properties = g_dbus_connection_call_sync(
            bus, kLogindName, info->path.c_str(), "org.freedesktop.DBus.Properties", "GetAll",
            g_variant_new("(s)", "org.freedesktop.login1.Session"), G_VARIANT_TYPE("(a{sv})"),
            G_DBUS_CALL_FLAGS_NONE, 3000, nullptr, &error);
        if (!properties) {
            g_clear_error(&error);
            return false;
        }
        GVariant* values = nullptr;
        g_variant_get(properties, "(@a{sv})", &values);
        const gchar* id = nullptr;
        g_variant_lookup(values, "Id", "&s", &id);
        info->id = id ? id : "";
        info->active = lookupBool(values, "Active", false);
        info->locked = lookupBool(values, "LockedHint", true);
        info->remote = lookupBool(values, "Remote", true);
        const gchar* type = nullptr;
        g_variant_lookup(values, "Type", "&s", &type);
        info->wayland = type && std::strcmp(type, "wayland") == 0;
        GVariant* userValue = g_variant_lookup_value(values, "User", G_VARIANT_TYPE("(uo)"));
        if (userValue) {
            const gchar* userPath = nullptr;
            g_variant_get(userValue, "(u&o)", &info->uid, &userPath);
            g_variant_unref(userValue);
        }
        GVariant* seatValue = g_variant_lookup_value(values, "Seat", G_VARIANT_TYPE("(so)"));
        if (seatValue) {
            const gchar* seat = nullptr;
            const gchar* seatPath = nullptr;
            g_variant_get(seatValue, "(&s&o)", &seat, &seatPath);
            info->seat = seat ? seat : "";
            g_variant_unref(seatValue);
        }
        g_variant_unref(values);
        g_variant_unref(properties);
        return !info->id.empty() && !info->seat.empty();
    }

    static bool lookupBool(GVariant* values, const char* name, bool fallback) {
        gboolean value = fallback;
        if (!g_variant_lookup(values, name, "b", &value)) return fallback;
        return value;
    }

    static bool isSupportedSession(const SessionInfo& info) {
        return info.active && !info.locked && !info.remote && info.wayland && !info.seat.empty();
    }

    static bool getProcessStartTime(uint32_t pid, uint64_t* startTime) {
        std::ifstream statFile("/proc/" + std::to_string(pid) + "/stat");
        std::string statLine;
        if (!statFile || !std::getline(statFile, statLine)) return false;

        const size_t commEnd = statLine.rfind(')');
        if (commEnd == std::string::npos || commEnd + 2 >= statLine.size()) return false;
        std::istringstream fields(statLine.substr(commEnd + 2));
        std::string value;
        for (unsigned field = 3; field <= 22; ++field) {
            if (!(fields >> value)) return false;
            if (field != 22) continue;

            char* end = nullptr;
            errno = 0;
            const unsigned long long parsed = std::strtoull(value.c_str(), &end, 10);
            if (errno != 0 || end == value.c_str() || *end != '\0') return false;
            *startTime = static_cast<uint64_t>(parsed);
            return *startTime != 0;
        }
        return false;
    }

    static bool checkPolkitAuthorization(GDBusConnection* bus, uint32_t uid, uint32_t pid,
                                         uint64_t processStartTime,
                                         bool* authorized, bool* challenge,
                                         std::string* errorMessage) {
        if (uid > static_cast<uint32_t>(std::numeric_limits<int32_t>::max())) return false;
        GVariantBuilder subjectDetails;
        g_variant_builder_init(&subjectDetails, G_VARIANT_TYPE("a{sv}"));
        g_variant_builder_add(&subjectDetails, "{sv}", "pid", g_variant_new_uint32(pid));
        g_variant_builder_add(&subjectDetails, "{sv}", "start-time",
                              g_variant_new_uint64(processStartTime));
        g_variant_builder_add(&subjectDetails, "{sv}", "uid",
                              g_variant_new_int32(static_cast<int32_t>(uid)));
        GVariantBuilder details;
        g_variant_builder_init(&details, G_VARIANT_TYPE("a{ss}"));
        GVariant* parameters = g_variant_new("((s@a{sv})s@a{ss}us)", "unix-process",
            g_variant_builder_end(&subjectDetails), kPolkitAction, g_variant_builder_end(&details),
            1u, "");
        GError* error = nullptr;
        GVariant* reply = g_dbus_connection_call_sync(
            bus, "org.freedesktop.PolicyKit1", "/org/freedesktop/PolicyKit1/Authority",
            "org.freedesktop.PolicyKit1.Authority", "CheckAuthorization", parameters,
            G_VARIANT_TYPE("((bba{ss}))"), G_DBUS_CALL_FLAGS_NONE, 120000, nullptr, &error);
        if (!reply) {
            if (errorMessage && error && error->message) *errorMessage = error->message;
            g_clear_error(&error);
            return false;
        }
        GVariant* authDetails = nullptr;
        gboolean isAuthorized = FALSE;
        gboolean isChallenge = FALSE;
        g_variant_get(reply, "((bb@a{ss}))", &isAuthorized, &isChallenge, &authDetails);
        *authorized = isAuthorized;
        *challenge = isChallenge;
        g_variant_unref(authDetails);
        g_variant_unref(reply);
        return true;
    }

    static gboolean onTick(gpointer userData) {
        auto* self = static_cast<InputHelper*>(userData);
        const gint64 now = g_get_monotonic_time();
        if (self->clientFd_ < 0) {
            if (self->pendingAcquires_ == 0 && self->idleSinceUs_ > 0 &&
                now - self->idleSinceUs_ >= 5000000) {
                g_main_loop_quit(self->loop_);
            }
            return G_SOURCE_CONTINUE;
        }
        if (now - self->lastSessionCheckUs_ >= 250000) {
            self->lastSessionCheckUs_ = now;
            if (!self->updateSessionState()) return G_SOURCE_CONTINUE;
        }
        if (!self->sessionActive_) return G_SOURCE_CONTINUE;

        self->readDevices();
        if (now - self->lastSnapshotUs_ >= 180000) {
            self->syncAllDeviceStates();
            self->lastSnapshotUs_ = now;
            self->sendState(InputBrokerMessageType::State, true);
        } else if ((self->relativeX_ != 0 || self->relativeY_ != 0) &&
                   now - self->lastMotionFlushUs_ >= 16000) {
            self->lastMotionFlushUs_ = now;
            self->sendState(InputBrokerMessageType::State, true);
        }
        return G_SOURCE_CONTINUE;
    }

    bool updateSessionState() {
        SessionInfo current;
        if (!getSessionInfoById(bus_, sessionId_, &current) || current.path != sessionPath_ ||
            current.id != sessionId_ || current.uid != sessionUid_ || current.seat != seat_) {
            stopClient();
            return false;
        }
        const bool allowed = isSupportedSession(current);
        if (!allowed && sessionActive_) {
            sessionActive_ = false;
            closeDevices();
            relativeX_ = relativeY_ = 0;
            sendState(InputBrokerMessageType::Suspended, true);
        } else if (allowed && !sessionActive_) {
            sessionActive_ = true;
            refreshDevices();
            sendState(InputBrokerMessageType::State, true);
        }
        return true;
    }

    static void onSessionPropertiesChanged(GDBusConnection*, const gchar*, const gchar*, const gchar*,
                                          const gchar*, GVariant*, gpointer userData) {
        auto* self = static_cast<InputHelper*>(userData);
        if (self->clientFd_ >= 0) self->updateSessionState();
    }

    static void onNameOwnerChanged(GDBusConnection*, const gchar*, const gchar*, const gchar*,
                                   const gchar*, GVariant* parameters, gpointer userData) {
        auto* self = static_cast<InputHelper*>(userData);
        const gchar* name = nullptr;
        const gchar* oldOwner = nullptr;
        const gchar* newOwner = nullptr;
        g_variant_get(parameters, "(&s&s&s)", &name, &oldOwner, &newOwner);
        if (self->clientFd_ >= 0 && name && self->sender_ == name && oldOwner && *oldOwner &&
            (!newOwner || !*newOwner)) {
            self->stopClient();
        }
    }

    static gboolean onClientSocket(gint, GIOCondition condition, gpointer userData) {
        auto* self = static_cast<InputHelper*>(userData);
        if (condition & (G_IO_HUP | G_IO_ERR | G_IO_NVAL)) {
            self->stopClient();
            return G_SOURCE_REMOVE;
        }
        if (condition & G_IO_IN) {
            char unexpected[64];
            ssize_t bytes = recv(self->clientFd_, unexpected, sizeof(unexpected), MSG_DONTWAIT);
            if (bytes > 0) {
                self->stopClient();
                return G_SOURCE_REMOVE;
            }
            if (bytes == 0 || (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR)) {
                self->stopClient();
                return G_SOURCE_REMOVE;
            }
        }
        return G_SOURCE_CONTINUE;
    }

    static gboolean onUdevReady(gint, GIOCondition condition, gpointer userData) {
        auto* self = static_cast<InputHelper*>(userData);
        if (condition & (G_IO_ERR | G_IO_HUP)) return G_SOURCE_CONTINUE;
        while (struct udev_device* device = udev_monitor_receive_device(self->monitor_)) {
            const char* action = udev_device_get_action(device);
            const char* syspath = udev_device_get_syspath(device);
            if (self->clientFd_ >= 0 && self->sessionActive_ && action && syspath) {
                if (std::strcmp(action, "remove") == 0) self->removeDevice(syspath);
                else self->addDevice(device);
                self->sendState(InputBrokerMessageType::State, false);
            }
            udev_device_unref(device);
        }
        return G_SOURCE_CONTINUE;
    }

    static gboolean onSignal(gpointer userData) {
        auto* self = static_cast<InputHelper*>(userData);
        if (self->loop_) g_main_loop_quit(self->loop_);
        return G_SOURCE_CONTINUE;
    }

    static bool deviceHasKeyEvents(int fd) {
        unsigned long eventBits[(EV_MAX / (8 * sizeof(unsigned long))) + 1] = {};
        return ioctl(fd, EVIOCGBIT(0, sizeof(eventBits)), eventBits) >= 0 &&
            (eventBits[EV_KEY / (8 * sizeof(unsigned long))] &
             (1UL << (EV_KEY % (8 * sizeof(unsigned long))))) != 0;
    }

    void refreshDevices() {
        if (!udev_ || clientFd_ < 0 || !sessionActive_) return;
        struct udev_enumerate* enumerate = udev_enumerate_new(udev_);
        if (!enumerate) return;
        udev_enumerate_add_match_subsystem(enumerate, "input");
        if (udev_enumerate_scan_devices(enumerate) >= 0) {
            struct udev_list_entry* devices = udev_enumerate_get_list_entry(enumerate);
            struct udev_list_entry* entry = nullptr;
            udev_list_entry_foreach(entry, devices) {
                const char* syspath = udev_list_entry_get_name(entry);
                struct udev_device* device = syspath ? udev_device_new_from_syspath(udev_, syspath) : nullptr;
                if (device) {
                    addDevice(device);
                    udev_device_unref(device);
                }
            }
        }
        udev_enumerate_unref(enumerate);
        sendState(InputBrokerMessageType::State, true);
    }

    void addDevice(struct udev_device* device) {
        const char* syspath = udev_device_get_syspath(device);
        const char* devnode = udev_device_get_devnode(device);
        const char* subsystem = udev_device_get_subsystem(device);
        const char* keyboard = udev_device_get_property_value(device, "ID_INPUT_KEYBOARD");
        const char* mouse = udev_device_get_property_value(device, "ID_INPUT_MOUSE");
        const char* keys = udev_device_get_property_value(device, "ID_INPUT_KEY");
        const char* joystick = udev_device_get_property_value(device, "ID_INPUT_JOYSTICK");
        const char* deviceSeat = udev_device_get_property_value(device, "ID_SEAT");
        const std::string seat = deviceSeat && *deviceSeat ? deviceSeat : "seat0";
        if (!syspath || !devnode || !subsystem || std::strcmp(subsystem, "input") != 0 ||
            std::strncmp(devnode, "/dev/input/event", 16) != 0 || seat != seat_ ||
            ((!keyboard || std::strcmp(keyboard, "1") != 0) && (!mouse || std::strcmp(mouse, "1") != 0) &&
             (!keys || std::strcmp(keys, "1") != 0 || (joystick && std::strcmp(joystick, "1") == 0)))) return;
        if (devices_.count(syspath)) return;

        int fd = open(devnode, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0 || !deviceHasKeyEvents(fd)) {
            if (fd >= 0) close(fd);
            return;
        }
        DeviceState state;
        state.fd = fd;
        state.syspath = syspath;
        syncDeviceState(state);
        devices_.emplace(state.syspath, std::move(state));
    }

    void removeDevice(const std::string& syspath) {
        auto found = devices_.find(syspath);
        if (found == devices_.end()) return;
        close(found->second.fd);
        devices_.erase(found);
    }

    void closeDevices() {
        for (auto& item : devices_) close(item.second.fd);
        devices_.clear();
        std::fill(std::begin(previousKeys_), std::end(previousKeys_), 0);
        previousButtons_ = 0;
    }

    void syncDeviceState(DeviceState& device) {
        constexpr size_t keyBytes = (KEY_MAX / 8) + 1;
        uint8_t keyBits[keyBytes] = {};
        device.keys.clear();
        device.mouseButtons = 0;
        if (ioctl(device.fd, EVIOCGKEY(sizeof(keyBits)), keyBits) < 0) return;
        for (unsigned code = 0; code <= KEY_MAX; ++code) {
            if (!(keyBits[code >> 3] & (1u << (code & 7)))) continue;
            if (code == BTN_LEFT) device.mouseButtons |= 1;
            else if (code == BTN_RIGHT) device.mouseButtons |= 2;
            else if (code == BTN_MIDDLE) device.mouseButtons |= 4;
            else {
                const PhysicalKey key = mapLinuxEvdevKey(static_cast<uint16_t>(code));
                if (key != PhysicalKey::None) device.keys.insert(key);
            }
        }
        device.dropped = false;
    }

    void syncAllDeviceStates() {
        for (auto& item : devices_) syncDeviceState(item.second);
    }

    void readDevices() {
        std::vector<std::string> removed;
        std::vector<struct pollfd> pollfds;
        std::vector<std::string> paths;
        pollfds.reserve(devices_.size());
        paths.reserve(devices_.size());
        for (const auto& item : devices_) {
            pollfds.push_back({item.second.fd, POLLIN, 0});
            paths.push_back(item.first);
        }
        if (pollfds.empty()) return;
        const int ready = poll(pollfds.data(), pollfds.size(), 0);
        if (ready <= 0) return;
        bool stateChanged = false;
        for (size_t i = 0; i < pollfds.size(); ++i) {
            const short events = pollfds[i].revents;
            if (events & (POLLERR | POLLHUP | POLLNVAL)) {
                removed.push_back(paths[i]);
                continue;
            }
            if (!(events & POLLIN)) continue;
            auto found = devices_.find(paths[i]);
            if (found == devices_.end()) continue;
            DeviceState& device = found->second;
            input_event event{};
            for (;;) {
                const ssize_t bytes = read(device.fd, &event, sizeof(event));
                if (bytes == static_cast<ssize_t>(sizeof(event))) {
                    if (device.dropped) {
                        if (event.type == EV_SYN && event.code == SYN_REPORT) {
                            syncDeviceState(device);
                            stateChanged = true;
                        }
                        continue;
                    }
                    if (event.type == EV_SYN && event.code == SYN_DROPPED) {
                        device.dropped = true;
                    } else if (event.type == EV_KEY && event.value != 2) {
                        const bool down = event.value != 0;
                        bool keyChanged = false;
                        if (event.code == BTN_LEFT || event.code == BTN_RIGHT || event.code == BTN_MIDDLE) {
                            const uint32_t bit = event.code == BTN_LEFT ? 1u : event.code == BTN_RIGHT ? 2u : 4u;
                            const uint32_t before = device.mouseButtons;
                            if (down) device.mouseButtons |= bit;
                            else device.mouseButtons &= ~bit;
                            keyChanged = before != device.mouseButtons;
                        } else {
                            const PhysicalKey key = mapLinuxEvdevKey(event.code);
                            if (key != PhysicalKey::None) {
                                keyChanged = down ? device.keys.insert(key).second : device.keys.erase(key) > 0;
                            }
                        }
                        if (keyChanged) {
                            sendState(InputBrokerMessageType::State, false);
                            if (clientFd_ < 0) return;
                        }
                    } else if (event.type == EV_REL) {
                        if (event.code == REL_X) relativeX_ += event.value;
                        else if (event.code == REL_Y) relativeY_ += event.value;
                    }
                    continue;
                }
                if (bytes == 0 || (bytes < 0 && errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR)) {
                    removed.push_back(paths[i]);
                }
                break;
            }
        }
        for (const std::string& path : removed) removeDevice(path);
        if (stateChanged) sendState(InputBrokerMessageType::State, false);
    }

    InputBrokerMessage currentState() const {
        InputBrokerMessage message;
        message.type = static_cast<uint16_t>(InputBrokerMessageType::State);
        if (sessionActive_ && !devices_.empty()) message.flags |= KUROCAT_INPUT_BROKER_FLAG_ACTIVE;
        for (const auto& item : devices_) {
            for (PhysicalKey key : item.second.keys) {
                const size_t index = static_cast<size_t>(key);
                if (index < KUROCAT_INPUT_BROKER_KEY_WORDS * 64) message.pressedKeys[index / 64] |= (uint64_t{1} << (index % 64));
            }
            message.mouseButtons |= item.second.mouseButtons;
        }
        message.relativeX = clampRelative(relativeX_);
        message.relativeY = clampRelative(relativeY_);
        return message;
    }

    static int32_t clampRelative(int64_t value) {
        return static_cast<int32_t>(std::clamp<int64_t>(
            value, std::numeric_limits<int32_t>::min(), std::numeric_limits<int32_t>::max()));
    }

    void sendState(InputBrokerMessageType type, bool force) {
        if (clientFd_ < 0) return;
        InputBrokerMessage message = currentState();
        message.type = static_cast<uint16_t>(type);
        bool changed = message.mouseButtons != previousButtons_;
        for (unsigned i = 0; i < KUROCAT_INPUT_BROKER_KEY_WORDS; ++i)
            changed = changed || message.pressedKeys[i] != previousKeys_[i];
        if (!force && !changed && message.relativeX == 0 && message.relativeY == 0) return;
        const ssize_t bytes = send(clientFd_, &message, sizeof(message), MSG_DONTWAIT | MSG_NOSIGNAL);
        if (bytes != static_cast<ssize_t>(sizeof(message))) {
            if (bytes < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) return;
            stopClient();
            return;
        }
        std::copy(std::begin(message.pressedKeys), std::end(message.pressedKeys), std::begin(previousKeys_));
        previousButtons_ = message.mouseButtons;
        relativeX_ = 0;
        relativeY_ = 0;
        lastMotionFlushUs_ = g_get_monotonic_time();
    }

    void suspendSession() {
        if (!sessionActive_) return;
        sessionActive_ = false;
        idleSinceUs_ = g_get_monotonic_time();
        closeDevices();
        relativeX_ = relativeY_ = 0;
        sendState(InputBrokerMessageType::Suspended, true);
    }

    void stopClient() {
        if (sessionSignalId_) {
            g_dbus_connection_signal_unsubscribe(bus_, sessionSignalId_);
            sessionSignalId_ = 0;
        }
        if (clientSourceId_) {
            g_source_remove(clientSourceId_);
            clientSourceId_ = 0;
        }
        if (clientFd_ >= 0) {
            close(clientFd_);
            clientFd_ = -1;
        }
        closeDevices();
        sender_.clear();
        sessionId_.clear();
        sessionPath_.clear();
        seat_.clear();
        sessionUid_ = 0;
        sessionActive_ = false;
        idleSinceUs_ = g_get_monotonic_time();
    }

    static void printError(const char* context, GError* error) {
        std::cerr << "kurocat-input-helper: " << context;
        if (error && error->message) std::cerr << ": " << error->message;
        std::cerr << '\n';
        if (error) g_error_free(error);
    }

    guint clientSourceId_ = 0;
};

} // namespace

int main() {
    InputHelper helper;
    return helper.run() ? 0 : 1;
}
