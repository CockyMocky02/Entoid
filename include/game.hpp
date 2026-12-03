#include <SFML/Graphics.hpp>

struct Position
{
    sf::Vector2f value;
};

struct Velocity
{
    sf::Vector2f value;
};

struct Acceleration
{
    sf::Vector2f value;
};

struct Ball
{
    float radius;
    float mass;
    float restitution;
};

struct Color
{
    sf::Color value;
};