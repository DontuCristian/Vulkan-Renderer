#include "App.h"

#include <iostream>
#include <stdexcept>

int main() {
    App app;

    try {
        app.Run();
    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        app.Cleanup();
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}