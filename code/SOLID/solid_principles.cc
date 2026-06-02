/**
 * SOLID Principles in Modern C++
 * --------------------------------
 * Domain: HTTP-like request pipeline (familiar from our networking work)
 * Each section shows a naive version, then progressively better alternatives.
 * The code IS the lesson — read it top to bottom.
 *
 * S — Single Responsibility Principle
 * O — Open/Closed Principle
 * L — Liskov Substitution Principle
 * I — Interface Segregation Principle
 * D — Dependency Inversion Principle
 */

#include <concepts>
#include <functional>
#include <iostream>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// ============================================================
// S — Single Responsibility Principle
// "A class should have only one reason to change."
// ============================================================

// BAD: this class does three unrelated things —
//   1. parses an HTTP request
//   2. logs it
//   3. writes it to a file
// If logging format changes, you touch this class.
// If file format changes, you touch this class.
// If HTTP parsing changes, you touch this class.
// Three reasons to change = three responsibilities.
namespace bad_srp {

class RequestHandler {
public:
    void handle(std::string_view raw) {
        // parse
        auto body = raw.substr(raw.find("\r\n\r\n") + 4);

        // log — unrelated to parsing
        std::cout << "[LOG] received: " << body << "\n";

        // file write — also unrelated
        // std::ofstream("log.txt") << body;
    }
};

} // namespace bad_srp

// GOOD: split into three classes, each with one job.
// Now each class has exactly one reason to change.
namespace good_srp {

struct Request {
    std::string body;
};

// responsibility: parse raw bytes into a Request
class RequestParser {
public:
    Request parse(std::string_view raw) {
        return { std::string(raw.substr(raw.find("\r\n\r\n") + 4)) };
    }
};

// responsibility: log a request
class RequestLogger {
public:
    void log(const Request& r) {
        std::cout << "[LOG] " << r.body << "\n";
    }
};

// responsibility: handle the request (business logic only)
class RequestHandler {
    RequestParser  parser_;
    RequestLogger  logger_;
public:
    void handle(std::string_view raw) {
        auto req = parser_.parse(raw);
        logger_.log(req);
        // ... process req
    }
};

} // namespace good_srp


// ============================================================
// O — Open/Closed Principle
// "Open for extension, closed for modification."
// Adding new behaviour should not require editing existing code.
// ============================================================

// BAD: every time a new compression type is added,
// you have to open this function and add a branch.
// The function is never "done".
namespace bad_ocp {

std::string compress(std::string_view data, std::string_view algorithm) {
    if (algorithm == "gzip")   return "gzip:" + std::string(data);
    if (algorithm == "brotli") return "brotli:" + std::string(data);
    // add "zstd" here next week, "lz4" the week after...
    return std::string(data);
}

} // namespace bad_ocp

// GOOD (C++20): define a concept that any compressor must satisfy,
// then write compress() once — it never needs to change again.
// New compressors are added by writing a new type, not editing this file.
namespace good_ocp {

template <typename T>
concept Compressor = requires(T c, std::string_view data) {
    { c.compress(data) } -> std::convertible_to<std::string>;
};

// compress() is now closed for modification — it is complete.
auto compress(Compressor auto& c, std::string_view data) {
    return c.compress(data);
}

struct GzipCompressor {
    std::string compress(std::string_view data) const {
        return "gzip:" + std::string(data);
    }
};

struct BrotliCompressor {
    std::string compress(std::string_view data) const {
        return "brotli:" + std::string(data);
    }
};

// Adding zstd next week: write ZstdCompressor. Done.
// You never touch compress() again.

} // namespace good_ocp


// ============================================================
// L — Liskov Substitution Principle
// "Subtypes must be substitutable for their base type."
// Code that works on a base type must work correctly on any derived type —
// with no surprises.
// ============================================================

// BAD: ReadOnlyConnection claims to be a Connection,
// but throws on send(). Code that holds a Connection*
// and calls send() will crash at runtime for this subtype.
// The subtype is NOT a valid substitute.
namespace bad_lsp {

struct Connection {
    virtual void send(std::string_view) { std::cout << "sent\n"; }
    virtual void receive()              { std::cout << "received\n"; }
};

struct ReadOnlyConnection : Connection {
    // ! violates LSP: inherits send() but can't honour the contract
    void send(std::string_view) override {
        throw std::runtime_error("read-only connection cannot send");
    }
};

} // namespace bad_lsp

// GOOD: split the interface at the semantic boundary.
// ReadableConnection and WritableConnection are separate concepts.
// Nothing pretends to be something it isn't.
namespace good_lsp {

template <typename T>
concept Readable = requires(T c) {
    { c.receive() } -> std::same_as<std::string>;
};

template <typename T>
concept Writable = requires(T c, std::string_view data) {
    { c.send(data) } -> std::same_as<void>;
};

template <typename T>
concept ReadWritable = Readable<T> && Writable<T>;

// Full duplex — both contracts honoured by construction.
struct TcpConnection {
    void        send(std::string_view data) { std::cout << "TCP send: " << data << "\n"; }
    std::string receive()                   { return "data"; }
};

// Read-only — only the Readable contract, nothing more.
struct LogTailConnection {
    std::string receive() { return "log line"; }
    // no send() — and that's fine, it never claimed to have one
};

} // namespace good_lsp


// ============================================================
// I — Interface Segregation Principle
// "Clients should not be forced to depend on interfaces they don't use."
// Fat interfaces force unrelated responsibilities onto implementors.
// ============================================================

// BAD: every handler must implement all three methods
// even if it only cares about one.
// A metrics-only handler still has to stub out auth and rate limiting.
namespace bad_isp {

struct IRequestHandler {
    virtual bool authenticate(std::string_view token) = 0;
    virtual bool rate_limit(std::string_view ip)      = 0;
    virtual void handle_body(std::string_view body)   = 0;
    virtual ~IRequestHandler() = default;
};

// This handler only cares about metrics — but must implement auth and rate limiting.
struct MetricsHandler : IRequestHandler {
    bool authenticate(std::string_view) override { return true; }  // ! stub
    bool rate_limit(std::string_view)   override { return true; }  // ! stub
    void handle_body(std::string_view body) override {
        std::cout << "metrics: body size = " << body.size() << "\n";
    }
};

} // namespace bad_isp

// GOOD: three narrow concepts, each independently satisfiable.
// Compose them at the call site for handlers that need multiple.
namespace good_isp {

template <typename T>
concept Authenticator = requires(T a, std::string_view token) {
    { a.authenticate(token) } -> std::same_as<bool>;
};

template <typename T>
concept RateLimiter = requires(T r, std::string_view ip) {
    { r.limit(ip) } -> std::same_as<bool>;
};

template <typename T>
concept BodyHandler = requires(T h, std::string_view body) {
    { h.handle(body) } -> std::same_as<void>;
};

// MetricsHandler satisfies only BodyHandler — no stubs, no lies.
struct MetricsHandler {
    void handle(std::string_view body) {
        std::cout << "metrics: body size = " << body.size() << "\n";
    }
};

// JwtAuth satisfies only Authenticator.
struct JwtAuth {
    bool authenticate(std::string_view token) {
        return token.starts_with("Bearer ");
    }
};

// A pipeline that composes all three — only at the point that needs all three.
template <Authenticator A, RateLimiter R, BodyHandler H>
void pipeline(A& auth, R& limiter, H& handler,
              std::string_view token, std::string_view ip, std::string_view body) {
    if (!auth.authenticate(token)) { std::cout << "auth failed\n"; return; }
    if (!limiter.limit(ip))        { std::cout << "rate limited\n"; return; }
    handler.handle(body);
}

} // namespace good_isp


// ============================================================
// D — Dependency Inversion Principle
// "High-level modules should not depend on low-level modules.
//  Both should depend on abstractions."
// Inject dependencies rather than constructing them internally.
// ============================================================

// BAD: Server directly constructs a FileLogger.
// You cannot test Server without a filesystem.
// You cannot swap to a database logger without editing Server.
namespace bad_dip {

class FileLogger {
public:
    void log(std::string_view msg) {
        // std::ofstream("server.log") << msg;
        std::cout << "[file] " << msg << "\n";
    }
};

class Server {
    FileLogger logger_; // ! concrete dependency baked in
public:
    void start() {
        logger_.log("server started");
    }
};

} // namespace bad_dip

// GOOD: Server depends on the Logger concept, not on any concrete type.
// The concrete logger is injected — Server never constructs it.
// In tests, inject a NullLogger. In prod, inject the real one.
// Server never changes when the logging strategy changes.
namespace good_dip {

template <typename T>
concept Logger = requires(T logger, std::string_view msg) {
    { logger.log(msg) } -> std::same_as<void>;
};

// Server is parameterised on any type satisfying Logger.
template <Logger L>
class Server {
    L& logger_; // reference — Server does not own the logger
public:
    explicit Server(L& logger) : logger_(logger) {}

    void start() {
        logger_.log("server started");
    }
};

// In prod:
struct FileLogger {
    void log(std::string_view msg) {
        std::cout << "[file] " << msg << "\n";
    }
};

// In tests — zero I/O, zero filesystem:
struct NullLogger {
    void log(std::string_view) {}
};

// CTAD (C++17): Server deduces L from the injected argument.
// server-main.cc:
//   FileLogger logger;
//   Server server(logger);   // L = FileLogger, deduced automatically
//   server.start();

} // namespace good_dip


// ============================================================
// Putting it all together — a minimal request pipeline
// that obeys all five principles.
// ============================================================

namespace pipeline {

// Each piece satisfies its own concept.
// Nothing knows about anything it doesn't need to.

struct Request { std::string body; std::string ip; std::string token; };

struct JwtAuth {
    bool authenticate(std::string_view token) {
        return token.starts_with("Bearer ");
    }
};

struct TokenBucket {
    bool limit(std::string_view) { return true; } // simplified
};

struct EchoHandler {
    void handle(std::string_view body) {
        std::cout << "echo: " << body << "\n";
    }
};

struct StdoutLogger {
    void log(std::string_view msg) {
        std::cout << "[log] " << msg << "\n";
    }
};

template <
    good_isp::Authenticator A,
    good_isp::RateLimiter   R,
    good_isp::BodyHandler   H,
    good_dip::Logger        L
>
class RequestPipeline {
    A& auth_;
    R& limiter_;
    H& handler_;
    L& logger_;
public:
    RequestPipeline(A& a, R& r, H& h, L& l)
        : auth_(a), limiter_(r), handler_(h), logger_(l) {}

    void process(const Request& req) {
        logger_.log("processing request");
        if (!auth_.authenticate(req.token))  { logger_.log("auth failed");     return; }
        if (!limiter_.limit(req.ip))          { logger_.log("rate limited");    return; }
        handler_.handle(req.body);
    }
};

} // namespace pipeline

int main() {
    // SOLID pipeline — each dependency injected, each piece replaceable.
    pipeline::JwtAuth      auth;
    pipeline::TokenBucket  limiter;
    pipeline::EchoHandler  handler;
    pipeline::StdoutLogger logger;

    pipeline::RequestPipeline pipeline(auth, limiter, handler, logger);

    pipeline::Request req {
        .body  = "hello world",
        .ip    = "127.0.0.1",
        .token = "Bearer abc123"
    };

    pipeline.process(req);
    return 0;
}