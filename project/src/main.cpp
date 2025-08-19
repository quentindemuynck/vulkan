#include "Application.h"
#include <iostream>
#include <cstdlib>
#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>

#if defined(_MSC_VER) && !defined(NDEBUG) && defined(HAVE_VLD)
// #include <vld.h>  
#endif


int main()
{
 QVR::Application app;

    try
    {
        glfwInit();

        app.run();

        glfwTerminate();

    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

