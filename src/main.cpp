#include <SFML/Graphics.hpp>

int main()
{
    sf::RenderWindow window(
        sf::VideoMode({800, 600}),
        "Ball Simulation"
    );

    window.setFramerateLimit(60);

    sf::CircleShape ball(25.f);
    ball.setFillColor(sf::Color::Cyan);
    ball.setOrigin({25.f, 25.f});
    ball.setPosition({400.f, 300.f});

    while (window.isOpen())
    {
        while (const auto event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
                window.close();
        }

        window.clear(sf::Color::Black);
        window.draw(ball);
        window.display();
    }
}