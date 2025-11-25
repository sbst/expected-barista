#include <iostream>
#include <optional>
#include <tl/expected.hpp>

enum class RoastLevel : int
{
    Light = 1,
    Medium,
    Dark
};

struct Beans
{
    RoastLevel roast;
    std::string origin;
    std::string name;
    int amount{};
};

struct GrindedBeans
{
    double distributionLevel{};
};

struct Coffee
{
    GrindedBeans grind;
    double temparature{};
    int pressure{};
};

struct Water
{
    double temperature{};
    double ph{};
};

struct Error
{
    int id{};
    std::string details;
};

tl::expected<GrindedBeans, Error> grind(Beans beans)
{
    std::cout << "grind" << std::endl;
    if (beans.amount > 23)
        return tl::make_unexpected(Error{1, "too many beans"});

    return GrindedBeans{beans.amount * static_cast<double>(beans.roast)};
}

tl::expected<GrindedBeans, Error> grindRec(Beans beans, Error error)
{
    std::cout << "grind recover" << std::endl;
    return GrindedBeans{23.0 * static_cast<int>(beans.roast)};
}

GrindedBeans distribute(GrindedBeans beans)
{
    std::cout << "distribute from " << beans.distributionLevel << std::endl;
    if (beans.distributionLevel <= 40)
        beans.distributionLevel += 60;
    else
        beans.distributionLevel = 100;
    return beans;
}

Error distributeErr(Error err)
{
    std::cout << "distribute with error" << std::endl;
    return err;
}

class ICoffeeMachine
{
public:
    virtual ~ICoffeeMachine() = default;
    virtual tl::expected<Coffee, Error> brew(GrindedBeans beans, Water water) const = 0;
};

class AdvancedMachine : public ICoffeeMachine
{
public:
    AdvancedMachine(int pressure) : m_pressure(pressure) {}
    AdvancedMachine(double temperature) : m_temperature(temperature) {}
    AdvancedMachine(int pressure, double temperature) : m_pressure(pressure), m_temperature(temperature) {}

    tl::expected<Coffee, Error> brew(GrindedBeans beans, Water water) const override
    {
        std::cout << "water temperature " << water.temperature << " pH " << water.ph << std::endl;
        std::cout << "brew with temperature " << m_temperature << " pressure " << m_pressure << std::endl;
        return Coffee{beans, m_temperature, m_pressure};
    }

    int m_pressure{9};
    double m_temperature{93};
};

class SimpleMachine : public ICoffeeMachine
{
public:
    tl::expected<Coffee, Error> brew(GrindedBeans beans, Water water) const override
    {
        std::cout << "water temperature " << water.temperature << " pH " << water.ph << std::endl;
        std::cout << "brew" << std::endl;
        return Coffee{beans, m_temperature, m_pressure};
    }

    int m_pressure{9};
    double m_temperature{93};
};

using Boiler = std::function<tl::expected<Water, Error>()>;
using Brewer = std::function<tl::expected<Coffee, Error>(Water)>;

class Barista
{
public:
    explicit Barista(Brewer brewer) : m_brewer(brewer)
    {
        m_boiler = []() { return Water{20, 9}; };
    }

    Barista(Boiler boiler, Brewer brewer) : m_boiler(boiler), m_brewer(brewer) {}

    void prepare()
    {
        if (auto result = m_boiler(); result.has_value())
        {
            m_water = result.value();
        }
        else
        {
            std::cout << "Prepare error " << result.error().id << ", details: " << result.error().details << std::endl;
        }
    }

    bool brew()
    {
        if (!m_water.has_value())
        {
            std::cout << "Water is not ready" << std::endl;
            return false;
        }

        if (auto result = m_brewer(m_water.value()); !result.has_value())
        {
            std::cout << "Brew error " << result.error().id << ", details: " << result.error().details << std::endl;
            return false;
        }
        return true;
    }

private:
    std::optional<Water> m_water;
    Boiler m_boiler;
    Brewer m_brewer;
};

Barista createEspresso(Beans beans)
{
    SimpleMachine machine;

    return Barista(Brewer([beans, machine](Water water)
                          { return grind(beans).map(distribute).map_error(distributeErr).and_then([machine, water](GrindedBeans beans) { return machine.brew(beans, water); }); }));
}

Barista createEspresso(Beans beans, int pressure, double temperature)
{
    AdvancedMachine machine(pressure, temperature);

    return Barista(Boiler([]() { return Water{20, 7.5}; }),
                   Brewer(
                       [beans, machine](Water water)
                       {
                           return grind(beans)
                               .or_else([beans](auto err) { return grindRec(beans, err); })                             // error, return another expected
                               .map(distribute)                                                                         // ok, modify value
                               .map_error(distributeErr)                                                                // error, modify error
                               .and_then([machine, water](GrindedBeans beans) { return machine.brew(beans, water); });  // ok, return another expected
                       }));
}

int main()
{
    {
        std::cout << "[main] Brewing default espresso" << std::endl;
        Beans beans{RoastLevel::Light, "Costa Rica", "Chinchilla", 18};
        auto maker = createEspresso(beans);
        maker.prepare();
        maker.brew();
        std::cout << "[main] done" << std::endl;
    }

    {
        std::cout << "[main] Brewing default error espresso" << std::endl;
        Beans beans{RoastLevel::Light, "Costa Rica", "Chinchilla", 100};
        auto maker = createEspresso(beans);
        maker.prepare();
        maker.brew();
        std::cout << "[main] done" << std::endl;
    }

    {
        std::cout << "Brewing espresso" << std::endl;
        Beans beans{RoastLevel::Light, "Costa Rica", "Chinchilla", 100};
        auto maker = createEspresso(beans, 9, 93.2);
        maker.prepare();
        maker.brew();
        std::cout << "[main] done" << std::endl;
    }

    return 0;
}
