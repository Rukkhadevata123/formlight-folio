module;
#include <csignal>
#include <cstdio>
#include <httplib.h>

module formlight.folio.commands;
import formlight.folio.content_urls;
import std;

namespace formlight::folio
{
namespace
{
namespace fs = std::filesystem;

std::atomic_flag interrupted;

void interrupt(int)
{
    // Socket shutdown and joining workers are not signal-safe.
    interrupted.test_and_set();
}

std::string utf8_path(const fs::path& path)
{
    const auto bytes = path.generic_u8string();
    return {bytes.begin(), bytes.end()};
}

bool serve_page(httplib::Response& res, const DevPages& pages, std::string_view path)
{
    const auto page = pages.html.find(path);
    if (page == pages.html.end())
        return false;
    auto html = page->second;
    static constexpr std::string_view client = R"(
(() => {
    const revision = document.currentScript.dataset.revision;
    const key = "folio-" + revision;
    const channel = navigator.locks && window.BroadcastChannel ? new BroadcastChannel(key) : null;
    if (channel) channel.onmessage = () => location.reload();

    // One stream per revision leaves HTTP/1.1 connections available for pages and assets.
    // Closing the owning tab releases its lock to the next tab.
    function watch() {
        const events = new EventSource("/__folio/events");
        events.onmessage = event => {
            if (event.data === revision) return;
            events.close();
            channel?.postMessage(event.data);
            location.reload();
        };
        return new Promise(() => {});
    }
    if (channel) navigator.locks.request(key, watch);
    else watch();
})();
</script>
)";
    const auto script = std::format("<script data-revision=\"{}\">{}", pages.revision, client);
    const auto end = html.rfind("</body>");
    html.insert(end == html.npos ? html.size() : end, script);
    res.set_content(std::move(html), "text/html; charset=utf-8");
    return true;
}

void serve_events(httplib::Response& res, const LivePages& live)
{
    res.set_chunked_content_provider("text/event-stream",
        [&live, sent = std::optional<std::uint64_t>{}](std::size_t, httplib::DataSink& sink) mutable {
            const auto revision = live.load()->revision;
            if (sent == revision)
            {
                // Return regularly so httplib can observe disconnects and server shutdown.
                std::this_thread::sleep_for(std::chrono::milliseconds(200));
                return true;
            }
            sent = revision;
            const auto message = std::format("data: {}\n\n", revision);
            return sink.write(message.data(), message.size());
        });
}

void configure_live_reload(httplib::Server& server, const LivePages& live)
{
    using Handler = httplib::Server::HandlerResponse;
    server.set_default_headers({{"Cache-Control", "no-store"}});
    server.set_pre_routing_handler([&live](const auto& req, auto& res) {
        if (req.path == "/__folio/events")
        {
            if (req.method == "GET")
                serve_events(res, live);
            else
            {
                res.status = 405;
                res.set_header("Allow", "GET");
            }
            return Handler::Handled;
        }
        if ((req.method != "GET" && req.method != "HEAD") || !req.path.starts_with('/'))
            return Handler::Unhandled;
        auto path = req.path.substr(1);
        if (path.empty() || path.ends_with('/'))
            path += "index.html";
        return serve_page(res, *live.load(), path) ? Handler::Handled : Handler::Unhandled;
    });
}

void mount_output(httplib::Server& server, const fs::path& directory, std::string_view root, const LivePages* live)
{
    const auto path = utf8_path(directory);
    const auto mount = decode_url_path(root);
    if (!mount)
        throw std::runtime_error(std::format("deployment path {}", mount.error()));

    // httplib matches decoded paths in registration order. Keep the local root available too.
    if (*mount != "/")
    {
        if (!server.set_mount_point(*mount, path))
            throw std::runtime_error("could not mount preview directory: " + path);
        server.set_pre_routing_handler([bare = mount->substr(0, mount->size() - 1), root](const auto& req, auto& res) {
            if (req.path != bare || (req.method != "GET" && req.method != "HEAD"))
                return httplib::Server::HandlerResponse::Unhandled;
            std::string location(root);
            if (location.starts_with("//"))
                location.insert(0, "/.");
            if (const auto query = req.target.find('?'); query != req.target.npos)
                location += req.target.substr(query);
            res.set_redirect(location, 302);
            return httplib::Server::HandlerResponse::Handled;
        });
    }
    if (!server.set_mount_point("/", path))
        throw std::runtime_error("could not mount preview directory: " + path);

    server.set_file_extension_and_mimetype_mapping("html", "text/html; charset=utf-8");
    server.set_file_extension_and_mimetype_mapping("txt", "text/plain; charset=utf-8");
    // The GET handler also answers HEAD, after static file lookup has missed.
    server.Get("/.*", [page = directory / "404.html", live](const auto&, auto& res) {
        res.status = 404;
        if (live)
            serve_page(res, *live->load(), "404.html");
        else if (fs::is_regular_file(fs::symlink_status(page)))
            res.set_file_content(utf8_path(page), "text/html; charset=utf-8");
    });
}
}

void serve_directory(const fs::path& directory, std::string_view root, std::uint16_t port, const LivePages* live)
{
    if (!fs::is_directory(directory))
        throw std::runtime_error("preview directory not found: " + utf8_path(directory) + ". Run folio build first.");

    httplib::Server server;
    mount_output(server, fs::canonical(directory), root, live);
    if (live)
        configure_live_reload(server, *live);
    // Two previews must never share a listening port and serve different sites at the same URL.
    server.set_socket_options([](auto socket) {
#ifdef _WIN32
        httplib::set_socket_opt(socket, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, 1);
#else
        httplib::set_socket_opt(socket, SOL_SOCKET, SO_REUSEADDR, 1);
#endif
    });
    if (!server.bind_to_port("127.0.0.1", port))
        throw std::runtime_error(std::format("could not listen on 127.0.0.1:{}", port));
    std::signal(SIGINT, interrupt);
    std::signal(SIGTERM, interrupt);
    std::jthread shutdown([&server](std::stop_token stop) {
        while (!stop.stop_requested() && !interrupted.test())
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        if (interrupted.test())
            server.stop();
    });
    std::println("Serving http://127.0.0.1:{}{}  Press Ctrl+C to stop.", port, root);
    std::fflush(stdout);
    if (!server.listen_after_bind() && !interrupted.test())
        throw std::runtime_error("preview listener failed");
}
}
