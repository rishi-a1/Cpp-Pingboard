#include <httplib.h>

#include "check.h"
#include <chrono>
#include <netdb.h>

// picks the right kind of check for the monitor
std::unique_ptr<Check> Check::create(CheckType type) {
    if (type == DNS) return std::make_unique<DnsCheck>();
    if (type == TCP) return std::make_unique<TcpCheck>();
    return std::make_unique<HttpCheck>();
}

// dns check: only looks up the hostname, no connection
CheckResult DnsCheck::run(Monitor& m) {
    std::string host = m.getUrl();
    host = host.substr(host.find("://") + 3);
    int slash = host.find("/");
    if (slash != -1) host = host.substr(0, slash);
    int colon = host.find(":");
    if (colon != -1) host = host.substr(0, colon);

    auto startTime = std::chrono::steady_clock::now();
    struct addrinfo* info = nullptr;
    int code = getaddrinfo(host.c_str(), nullptr, nullptr, &info);
    auto endTime = std::chrono::steady_clock::now();
    int latencyMs = (int)std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime).count();
    if (info) freeaddrinfo(info);

    std::string error = "";
    if (code != 0) error = gai_strerror(code);
    return {code == 0, latencyMs, error};
}

CheckResult HttpCheck::run(Monitor& m) {
    std::string url = m.getUrl();

    // splitting the url into the host and the path to work with them separately
    std::string host = url;
    std::string path = "/";
    int hostStart = url.find("://") + 3;
    int slash = url.find("/", hostStart);
    if (slash != -1) {
        host = url.substr(0, slash);
        path = url.substr(slash);
    }
    // making a client in the library
    httplib::Client client(host);
    client.set_connection_timeout(m.getTimeoutSeconds());
    client.set_read_timeout(m.getTimeoutSeconds());
    client.set_follow_location(true);

    // using auto to aauto cast to the type returned by chrono which tracks time
    auto startTime = std::chrono::steady_clock::now();
    // this is a response from the server that has all the regular properties of a http response
    // this includes status, headers, body etc
    httplib::Result result = client.Get(path);
    auto endTime = std::chrono::steady_clock::now();
    int latencyMs = (int)std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime).count();

    bool reachable = false;
    if (result) {
        if (result->status < 400) {
            reachable = true;
        }
    }

    std::string error = "";
    if (!result) {
        error = httplib::to_string(result.error());
    } else if (result->status >= 400) {
        error = "HTTP " + std::to_string(result->status);
    }

    return {reachable, latencyMs, error};
}

// tcp check: the port counts as up if we were able to connect to it
CheckResult TcpCheck::run(Monitor& m) {
    CheckResult result = HttpCheck::run(m);
    std::string noConnection = httplib::to_string(httplib::Error::Connection);
    std::string timedOut = httplib::to_string(httplib::Error::ConnectionTimeout);
    if (result.error == noConnection || result.error == timedOut) {
        result.reachable = false;
    } else {
        result.reachable = true;
        result.error = "";
    }
    return result;
}