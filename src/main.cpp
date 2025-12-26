#include <iostream>

#include "Application.h"

int main(int argc, char** argv)
{
    HS::vector<HS::string> arguments;
    for (int i = 0; i < argc; ++i)
    {
        arguments.push_back(HS::string(argv[i]));
    }
    HS::Application::Instance().Run(arguments);
}
