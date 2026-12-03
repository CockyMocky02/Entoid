#include <SFML/Graphics.hpp>
#include <iostream>

int main()
{
    sf::RenderWindow window(
        sf::VideoMode({800, 600}),
        "ECS");

    while (window.isOpen())
    {

        while (const std::optional<sf::Event> event = window.pollEvent())
        {

            if (event.value().is<sf::Event::Closed>())
            {
                window.close();
            }
        }

        // window.clear(sf::Color(30, 30, 50));

        window.display();
    }

    return 0;
}
