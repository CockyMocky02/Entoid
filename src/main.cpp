#include "game.hpp"

int main()
{
    sf::RenderWindow window(
        sf::VideoMode({800, 600}),
        "Ball Simulation");

    window.setFramerateLimit(60);

    std::vector<sf::Event> events;
    ECS ecs = build_game(&window, events);

    sf::Clock clock;

    while (window.isOpen())
    {
        float dt = clock.restart().asSeconds();

        events.clear();

        while (const auto event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
                window.close();

            events.push_back(*event);
        }

        if (!window.isOpen())
            break;

        window.clear(sf::Color::Black);

        sf::Clock benchmark;

        ecs.update(dt);

        float elapsed_ms = benchmark.getElapsedTime().asSeconds() * 1000.f;

        window.setTitle(
            "Update: " + std::to_string(elapsed_ms) + " ms" + " | FPS: " + std::to_string(1.f / dt));

        window.display();
    }
}