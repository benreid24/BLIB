#ifndef SIMPLEBLACKHOLESINK_HPP
#define SIMPLEBLACKHOLESINK_HPP

#include "../Particle.hpp"
#include "Movable.hpp"
#include <BLIB/Objects/2D/Circle.hpp>
#include <BLIB/Particles/Sink.hpp>
#include <BLIB/Random/Random.hpp>

class SimpleBlackHoleSink
: public bl::pcl::Sink<Particle>
, public Movable {
public:
    static constexpr float MinRadius = 20.f;
    static constexpr float MaxRadius = 50.f;
    static constexpr float MinAccel  = 75.f;
    static constexpr float EatRadius = 4.f;

    SimpleBlackHoleSink(const glm::vec2& pos, bl::engine::World& world, bl::rc::Scene* scene)
    : Movable(pos)
    , radius(bl::rand::Random::get<float>(MinRadius, MaxRadius)) {
        circle.create(world, 3.f);
        circle.setFillColor(sf::Color::Black);
        circle.setOutlineThickness(1.f);
        circle.setOutlineColor(sf::Color(255, 196, 0));
        circle.getTransform().setPosition(pos);
        circle.getTransform().setOrigin({4.f, 4.f});
        circle.addToScene(scene, bl::rc::UpdateSpeed::Dynamic);
    }

    virtual ~SimpleBlackHoleSink() = default;

    virtual void update(Proxy& proxy, std::span<Particle> particles, float dt, float) override {
        const float rsqrd = radius * radius;

        for (Particle& p : particles) {
            const glm::vec2 diff     = pos - p.pos;
            const float     distSqrd = diff.x * diff.x + diff.y * diff.y;

            if (distSqrd > rsqrd) { continue; }

            if (distSqrd <= EatRadius * EatRadius) { proxy.destroy(p); }
            else {
                const float     accel = MinAccel * rsqrd / distSqrd;
                const glm::vec2 dir   = glm::normalize(diff);
                p.vel += dir * accel * dt;
            }
        }

        circle.getTransform().setPosition(pos);
    }

private:
    bl::obj::o2d::Circle circle;
    const float          radius;
};

#endif
