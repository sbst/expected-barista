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

tl::expected<GrindedBeans, Error> grind(Beans beans, double amount)
{
    std::cout << "grind" << std::endl;
    if (amount > 23)
        return tl::make_unexpected(Error{1, "too many beans"});

    return GrindedBeans{amount * static_cast<int>(beans.roast)};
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
    virtual tl::expected<Coffee, Error> brew(GrindedBeans beans) = 0;
};

class AdvancedMachine : public ICoffeeMachine
{
public:
    explicit AdvancedMachine(int pressure) : m_pressure(pressure) {}
    explicit AdvancedMachine(double temperature) : m_temperature(temperature) {}
    AdvancedMachine(int pressure, double temperature) : m_pressure(pressure), m_temperature(temperature) {}

    tl::expected<Coffee, Error> brew(GrindedBeans beans) override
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
    tl::expected<Coffee, Error> brew(GrindedBeans beans) override
    {
        std::cout << "brew" << std::endl;
        return Coffee{beans, m_temperature, m_pressure};
    }

    int m_pressure{9};
    double m_temperature{93};
};

tl::expected<Coffee, Error> make(ICoffeeMachine& machine)
{
    Beans beans{RoastLevel::Light, "Costa Rica", "Chinchilla"};
    return grind(beans, 100)
        .or_else([beans](auto err) { return grindRec(beans, err); })                // error, return another expected
        .map(distribute)                                                            // ok, modify value
        .map_error(distributeErr)                                                   // error, modify error
        .and_then([&machine](GrindedBeans beans) { return machine.brew(beans); });  // ok, return another expected
}

int main()
{
    // AdvancedMachine machine(6, 91);
    SimpleMachine machine;
    if (auto coffee = make(machine); coffee.has_value())
    {
        std::cout << "coffee " << coffee.value().grind.distributionLevel << " distributed" << std::endl;
        std::cout << "coffee " << coffee.value().temparature << " temp" << std::endl;
        std::cout << "coffee " << coffee.value().pressure << " pressure" << std::endl;
    }
    else
    {
        std::cerr << "Error: id " << coffee.error().id << " details " << coffee.error().details << std::endl;
    }

    return 0;
}
