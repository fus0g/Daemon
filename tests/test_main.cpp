// SPDX-License-Identifier: MIT
// Test runner: executes every group and reports the failure count.
#include <cstdlib>
#include <unistd.h>
import std;

int failures = 0;

void runBaseTests();
void runTextTests();
void runServicesTests();
void runUiTests();
void testMarkdown();
void testMarkdownLayout();
void testMarkdownDepth();
void testReadOnlyBuffer();
void testImages();
void testNotebook();
void testNotebookVirtualDoc();
void testCondense();

int main() {
    // The tests must never touch the user's own files (recent projects, trusted folders, settings, sessions, downloaded tools):
    // every XDG location points into a throw-away folder for the whole run.
    const auto sandbox = std::filesystem::temp_directory_path() / std::format("daemon-tests-{}", ::getpid());
    std::filesystem::remove_all(sandbox);
    for (const char* name : {"XDG_CONFIG_HOME", "XDG_STATE_HOME", "XDG_DATA_HOME", "XDG_CACHE_HOME"})
        ::setenv(name, (sandbox / (std::string(name).substr(4))).c_str(), 1);
    runBaseTests();
    runTextTests();
    testMarkdown();
    testMarkdownLayout();
    testMarkdownDepth();
    testReadOnlyBuffer();
    testImages();
    testNotebook();
    testNotebookVirtualDoc();
    testCondense();
    runServicesTests();
    runUiTests();
    std::filesystem::remove_all(sandbox);
    if (failures == 0) std::println("all tests passed");
    return failures == 0 ? 0 : 1;
}
