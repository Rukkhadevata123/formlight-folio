module;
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

std::string utf8_path(const fs::path& path)
{
    const auto bytes = path.generic_u8string();
    return {bytes.begin(), bytes.end()};
}

void mount_output(httplib::Server& server, const fs::path& directory, std::string_view root)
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
    server.Get("/.*", [page = directory / "404.html"](const auto&, auto& res) {
        res.status = 404;
        if (fs::is_regular_file(fs::symlink_status(page)))
            res.set_file_content(utf8_path(page), "text/html; charset=utf-8");
    });
}
}

void serve_directory(const fs::path& directory, std::string_view root, std::uint16_t port, bool dev)
{
    if (!fs::is_directory(directory))
        throw std::runtime_error("preview directory not found: " + utf8_path(directory) + ". Run folio build first.");

    httplib::Server server;
    if (dev)
        server.set_default_headers({{"Cache-Control", "no-store"}});
    mount_output(server, fs::canonical(directory), root);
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
    std::println("Serving http://127.0.0.1:{}{}  Press Ctrl+C to stop.", port, root);
    std::fflush(stdout);
    if (!server.listen_after_bind())
        throw std::runtime_error("preview listener failed");
}
}
