#ifndef WEB_SERVER_H
#define WEB_SERVER_H

#include "HajjSystem.h"
#include <string>

// Minimal single-threaded HTTP server (Winsock on Windows, POSIX sockets elsewhere).
// Serves web/index.html and routes /api/* requests to the HajjSystem JSON API methods.
// It only listens on 127.0.0.1 (localhost) because the API has no authentication.
//
// Returns a process exit code (0 = clean shutdown, 1 = could not start).
int runWebServer(HajjSystem& system, int port, const std::string& webDir);

#endif
