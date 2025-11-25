#include <iostream>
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
    virtual tl::expected<Coffee, Error> brew(GrindedBeans beans) const = 0;
};

class AdvancedMachine : public ICoffeeMachine
{
public:
    explicit AdvancedMachine(int pressure) : m_pressure(pressure) {}
    explicit AdvancedMachine(double temperature) : m_temperature(temperature) {}
    AdvancedMachine(int pressure, double temperature) : m_pressure(pressure), m_temperature(temperature) {}

    tl::expected<Coffee, Error> brew(GrindedBeans beans) const override
    {
        std::cout << "brew with temperature " << m_temperature << " pressure " << m_pressure << std::endl;
        return Coffee{beans, m_temperature, m_pressure};
    }

    int m_pressure{9};
    double m_temperature{93};
};

class SimpleMachine : public ICoffeeMachine
{
public:
    tl::expected<Coffee, Error> brew(GrindedBeans beans) const override
    {
        std::cout << "brew" << std::endl;
        return Coffee{beans, m_temperature, m_pressure};
    }

    int m_pressure{9};
    double m_temperature{93};
};

class Exec
{
public:
    explicit Exec(std::function<tl::expected<Coffee, Error>()> func) : m_func(func) {}
    tl::expected<Coffee, Error> make()
    {
        return m_func();
    }

private:
    std::function<tl::expected<Coffee, Error>()> m_func;
};

class Barista
{
public:
    explicit Barista(Exec exec) : m_exec(exec) {}
    bool make()
    {
        if (auto result = m_exec.make(); result.has_value())
        {
            std::cout << "ready" << std::endl;
        }
        else
        {
            std::cout << "error " << result.error().id << ", details: " << result.error().details << std::endl;
            return false;
        }
        return true;
    }

private:
    Exec m_exec;
};

Barista createEspresso(Beans beans)
{
    SimpleMachine machine;

    return Barista(
        Exec([beans, machine]() { return grind(beans).map(distribute).map_error(distributeErr).and_then([machine](GrindedBeans beans) { return machine.brew(beans); }); }));
}

Barista createEspresso(Beans beans, int pressure, double temperature)
{
    AdvancedMachine machine(pressure, temperature);

    return Barista(Exec(
        [beans, machine]()
        {
            return grind(beans)
                .or_else([beans](auto err) { return grindRec(beans, err); })               // error, return another expected
                .map(distribute)                                                           // ok, modify value
                .map_error(distributeErr)                                                  // error, modify error
                .and_then([machine](GrindedBeans beans) { return machine.brew(beans); });  // ok, return another expected
        }));
}

int main()
{
    {
        std::cout << "[main] Brewing default espresso" << std::endl;
        Beans beans{RoastLevel::Light, "Costa Rica", "Chinchilla", 100};
        auto maker = createEspresso(beans);
        maker.make();
        std::cout << "[main] done" << std::endl;
    }

    {
        std::cout << "Brewing espresso" << std::endl;
        Beans beans{RoastLevel::Light, "Costa Rica", "Chinchilla", 100};
        auto maker = createEspresso(beans, 9, 93.2);
        maker.make();
        std::cout << "[main] done" << std::endl;
    }

    return 0;
}
