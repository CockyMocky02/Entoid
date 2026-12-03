#include <SFML/Graphics.hpp>
#include "ecs.hpp"

struct Position
{
    sf::Vector2f value;
};

struct Velocity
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

class RenderingSystem : public ISystem
{
private:
    sf::RenderWindow *window;

public:
    RenderingSystem(sf::RenderWindow *iwindow)
    {
        this->window = iwindow;
    }

    void update(ECS &ecs, float dt) override
    {
        sf::CircleShape sfBall;
        for (EntityID id : ecs.query<Position, Ball, Color>())
        {
            const auto *pos = ecs.get<Position>(id);
            const auto *ball = ecs.get<Ball>(id);
            const auto *color = ecs.get<Color>(id);

            sfBall.setRadius(ball->radius);
            sfBall.setFillColor(color->value);
            sfBall.setOrigin({ball->radius, ball->radius});
            sfBall.setPosition(pos->value);

            this->window->draw(sfBall);
        }
    }
};

class CollisionSystem : public ISystem
{
    sf::RenderWindow *window;

public:
    CollisionSystem(sf::RenderWindow *iwindow)
    {
        this->window = iwindow;
    }

    void update(ECS &ecs, float dt) override
    {
        sf::Vector2u window_size = this->window->getSize();
        for (EntityID id : ecs.query<Position, Velocity, Ball>())
        {
            auto *pos = ecs.get_mut<Position>(id);
            auto *vel = ecs.get_mut<Velocity>(id);
            const auto *ball = ecs.get<Ball>(id);

            float r = ball->radius;

            // Left wall
            if (pos->value.x < r)
            {
                pos->value.x = r;
                vel->value.x = std::abs(vel->value.x)* ball->restitution;
            }

            // Right wall
            if (pos->value.x > window_size.x - r)
            {
                pos->value.x = window_size.x - r;
                vel->value.x = -std::abs(vel->value.x)* ball->restitution;
            }

            // Ceiling
            if (pos->value.y < r)
            {
                pos->value.y = r;
                vel->value.y = std::abs(vel->value.y)* ball->restitution;
            }

            // Floor
            if (pos->value.y > window_size.y - r)
            {
                pos->value.y = window_size.y - r;
                vel->value.y = -std::abs(vel->value.y) * ball->restitution;
            }
        }
    }
};

class GravitySystem : public ISystem
{
private:
    float g;

public:
    GravitySystem(float ig)
    {
        this->g = ig;
    }
    void update(ECS &ecs, float dt) override
    {
        sf::Vector2f down(0.f, 1.f);
        for (EntityID id : ecs.query<Velocity>())
        {
            auto *vel = ecs.get_mut<Velocity>(id);

            vel->value = vel->value + down * dt * g;
        }
    }
};

class MovementSystem : public ISystem
{
public:
    void update(ECS &ecs, float dt) override
    {
        sf::Vector2f down(0.f, 1.f);
        for (EntityID id : ecs.query<Position, Velocity>())
        {
            const auto *vel = ecs.get<Velocity>(id);
            auto *pos = ecs.get_mut<Position>(id);

            pos->value = pos->value + dt * vel->value;
        }
    }
};

class SpawnSystem : public ISystem
{
private:
    const std::vector<sf::Event> &events;

public:
    SpawnSystem(const std::vector<sf::Event> &events)
        : events(events)
    {
    }

    void update(ECS &ecs, float dt) override
    {
        for (const auto &event : events)
        {
            if (const auto *click =
                    event.getIf<sf::Event::MouseButtonPressed>())
            {
                if (click->button == sf::Mouse::Button::Left)
                {
                    sf::Vector2f position(click->position);

                    ecs.create_entity_and_link_components(
                        Position{position},
                        Velocity{{0.f, 0.f}},
                        Ball{20.f, 1.f, 0.9f},
                        Color{sf::Color::Cyan});
                }
            }
        }
    }
};

class BallCollisionSystem : public ISystem
{
private:
    struct BallView
    {
        Position *pos;
        Velocity *vel;
        const Ball *ball;
    };

public:
    void update(ECS &ecs, float dt) override
    {
        std::vector<EntityID> allballs =
            ecs.query<Position, Velocity, Ball>();

        std::vector<BallView> balls;
        balls.reserve(allballs.size());

        for (EntityID id : allballs)
        {
            balls.push_back({ecs.get_mut<Position>(id),
                             ecs.get_mut<Velocity>(id),
                             ecs.get<Ball>(id)});
        }

        for (size_t i = 0; i < balls.size(); ++i)
        {
            auto &ball1 = balls[i];

            for (size_t j = i + 1; j < balls.size(); ++j)
            {
                auto &ball2 = balls[j];

                const auto connection_v = ball2.pos->value - ball1.pos->value;
                const auto distance = connection_v.length();
                const auto overlap = ball2.ball->radius + ball1.ball->radius - distance;

                if (overlap > 0)
                {
                    // Normalize, we don't need to call normalize()
                    const auto collision_normal = connection_v / distance;

                    const auto vrel = ball2.vel->value - ball1.vel->value;

                    float normal_velocity = vrel.dot(collision_normal);

                    if (normal_velocity < 0)
                    {
                        float e = std::min(ball1.ball->restitution, ball2.ball->restitution);
                        float j = (-(1 + e) * (normal_velocity)) / (1 / ball1.ball->mass + 1 / ball2.ball->mass);
                        const auto J = j*collision_normal;

                        ball1.vel->value = ball1.vel->value - J/ball1.ball->mass;
                        ball2.vel->value =ball2.vel->value + J/ball2.ball->mass;
                    }

                    ball1.pos->value -= (overlap / 2) * collision_normal;
                    ball2.pos->value += (overlap / 2) * collision_normal;
                }
            }
        }
    }
};

ECS build_game(sf::RenderWindow *iwindow, const std::vector<sf::Event> &events)
{
    ECS out_ecs;

    out_ecs.add_component<Position>();
    out_ecs.add_component<Velocity>();
    out_ecs.add_component<Ball>();
    out_ecs.add_component<Color>();

    out_ecs.add_system<SpawnSystem>(events);
    out_ecs.add_system<GravitySystem>(981.f);
    out_ecs.add_system<MovementSystem>();
    out_ecs.add_system<BallCollisionSystem>();
    out_ecs.add_system<CollisionSystem>(iwindow);
    out_ecs.add_system<RenderingSystem>(iwindow);

    return out_ecs;
}