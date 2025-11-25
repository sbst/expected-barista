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
    double distributionLevel{0};
};

struct Coffee
{
    GrindedBeans grind;
    double temparature{0};
};

struct Error
{
    int id{0};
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

tl::expected<Coffee, Error> brew(GrindedBeans beans, double temperature)
{
    std::cout << "brew" << std::endl;
    return Coffee{beans, temperature};
}

tl::expected<Coffee, Error> make()
{
    Beans beans{RoastLevel::Light, "Costa Rica", "Chinchilla"};
    double temperature = 90;
    return grind(beans, 100)
        .or_else([beans](auto err) { return grindRec(beans, err); })                        // error, return another expected
        .map(distribute)                                                                    // ok, modify value
        .map_error(distributeErr)                                                           // error, modify error
        .and_then([temperature](GrindedBeans beans) { return brew(beans, temperature); });  // ok, return another expected
}

int main()
{
    if (auto coffee = make(); coffee.has_value())
    {
        std::cout << "coffee " << coffee.value().grind.distributionLevel << " distributed" << std::endl;
        std::cout << "coffee " << coffee.value().temparature << " temp" << std::endl;
    }
    else
    {
        std::cerr << "Error: id " << coffee.error().id << " details " << coffee.error().details << std::endl;
    }

    return 0;
}
