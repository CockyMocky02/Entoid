#include <SFML/Graphics.hpp>
#include "ecs.hpp"
#include <random>

#define PI 3.14159f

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

#include <cmath>
#include <algorithm>

class CollisionSystem : public ISystem
{
private:
    sf::RenderWindow *window;
    unsigned int iterations;

    struct BallView
    {
        Position *pos;
        Velocity *vel;
        const Ball *ball;
    };

    void resolve_wall_collision(
        BallView &b,
        const sf::Vector2f &window_size)
    {
        auto &pos = b.pos->value;
        auto &vel = b.vel->value;

        const float r = b.ball->radius;
        const float e = b.ball->restitution;

        // Left wall
        if (pos.x < r)
        {
            pos.x = r;

            if (vel.x < 0.f)
                vel.x *= -e;
        }

        // Right wall
        if (pos.x > window_size.x - r)
        {
            pos.x = window_size.x - r;

            if (vel.x > 0.f)
                vel.x *= -e;
        }

        // Ceiling
        if (pos.y < r)
        {
            pos.y = r;

            if (vel.y < 0.f)
                vel.y *= -e;
        }

        // Floor
        // Floor
        const float floor = window_size.y - r;

        if (pos.y > floor)
        {
            const float penetration = pos.y - floor;

            pos.y = floor;

            if (vel.y > 0.f)
            {
                const float corrected_speed_squared =
                    vel.y * vel.y - 2.f * 981.f * penetration;

                vel.y = -e * std::sqrt(
                                 std::max(0.f, corrected_speed_squared));
            }
        }
    }

    void resolve_ball_collision(BallView &a, BallView &b)
    {
        auto &pos1 = a.pos->value;
        auto &pos2 = b.pos->value;

        auto &vel1 = a.vel->value;
        auto &vel2 = b.vel->value;

        const float radius_sum =
            a.ball->radius + b.ball->radius;

        const auto delta = pos2 - pos1;
        const float distance_squared = delta.lengthSquared();

        // No collision
        if (distance_squared >= radius_sum * radius_sum)
            return;

        const float distance = std::sqrt(distance_squared);

        // Handle identical center positions
        const sf::Vector2f normal =
            distance > 0.f
                ? delta / distance
                : sf::Vector2f{1.f, 0.f};

        const float overlap = radius_sum - distance;

        const float inv_mass1 = 1.f / a.ball->mass;
        const float inv_mass2 = 1.f / b.ball->mass;
        const float inv_mass_sum = inv_mass1 + inv_mass2;

        const auto relative_velocity = vel2 - vel1;

        const float normal_velocity =
            relative_velocity.dot(normal);

        // Only apply impulse if the balls are approaching
        if (normal_velocity < 0.f)
        {
            const float e = std::min(
                a.ball->restitution,
                b.ball->restitution);

            const float j =
                -(1.f + e) * normal_velocity / inv_mass_sum;

            const auto impulse = j * normal;

            vel1 -= impulse * inv_mass1;
            vel2 += impulse * inv_mass2;
        }

        // Mass-weighted positional correction
        const auto correction =
            (overlap / inv_mass_sum) * normal;

        pos1 -= correction * inv_mass1;
        pos2 += correction * inv_mass2;
    }

public:
    CollisionSystem(
        sf::RenderWindow *window,
        unsigned int iterations = 6)
        : window(window), iterations(iterations)
    {
    }

    void update(ECS &ecs, float dt) override
    {
        const sf::Vector2f window_size(window->getSize());

        const auto ids =
            ecs.query<Position, Velocity, Ball>();

        std::vector<BallView> balls;
        balls.reserve(ids.size());

        // Retrieve components only once per update
        for (EntityID id : ids)
        {
            balls.push_back({ecs.get_mut<Position>(id),
                             ecs.get_mut<Velocity>(id),
                             ecs.get<Ball>(id)});
        }

        // Resolve existing wall penetrations first
        for (auto &ball : balls)
        {
            resolve_wall_collision(ball, window_size);
        }

        // Iterative collision solver
        for (unsigned int pass = 0; pass < iterations; ++pass)
        {
            // Ball-to-ball collisions
            for (size_t i = 0; i < balls.size(); ++i)
            {
                for (size_t j = i + 1; j < balls.size(); ++j)
                {
                    resolve_ball_collision(balls[i], balls[j]);
                }
            }

            // Resolve wall penetrations caused by ball collisions
            for (auto &ball : balls)
            {
                resolve_wall_collision(ball, window_size);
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
    std::mt19937 rng;
    std::uniform_int_distribution<int> dist;
    std::uniform_real_distribution<float> fdist;

public:
    SpawnSystem(const std::vector<sf::Event> &events)
        : events(events), rng(42), dist(0, 255), fdist(0, 1.0)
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

                    const auto r = static_cast<std::uint8_t>(dist(rng));
                    const auto g = static_cast<std::uint8_t>(dist(rng));
                    const auto b = static_cast<std::uint8_t>(dist(rng));

                    const auto radius = fdist(rng) * 20 + 10.f;
                    const auto mass = PI * radius * radius;

                    ecs.create_entity_and_link_components(
                        Position{position},
                        Velocity{{0.f, 0.f}},
                        Ball{radius, mass, 0.9f},
                        Color{sf::Color(r, g, b)});
                }
            }
        }
    }
};

class EnergySystem : public ISystem
{
public:
    void update(ECS &ecs, float dt) override
    {
        float total_energy = 0.f;
        for (EntityID id : ecs.query<Position, Velocity, Ball>())
        {
            const auto *pos = ecs.get<Position>(id);
            const auto *vel = ecs.get<Velocity>(id);
            const auto *ball = ecs.get<Ball>(id);

            total_energy += 0.5f * vel->value.lengthSquared() * ball->mass;
            total_energy -= ball->mass * pos->value.y * 981.f;
        }
        std::cout << total_energy << std::endl;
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
    out_ecs.add_system<GravitySystem>(981.f * 0.5f);
    out_ecs.add_system<MovementSystem>();
    out_ecs.add_system<GravitySystem>(981.f * 0.5f);
    out_ecs.add_system<CollisionSystem>(iwindow);
    out_ecs.add_system<RenderingSystem>(iwindow);
    out_ecs.add_system<EnergySystem>();

    return out_ecs;
}