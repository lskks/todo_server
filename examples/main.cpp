#include <iostream>
#include <todo/version.h>

int main()
{
    std::cout << "TODO Server version: " 
              << todo::version() << "\n";
}
