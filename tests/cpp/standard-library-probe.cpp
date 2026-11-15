/**
 * @file standard-library-probe.cpp
 * @brief Assesses the next libstdc++ integration boundary (not yet qualified).
 */
#include <string>
#include <vector>
#include <stdexcept>

int main()
{
    const std::vector<std::string> values = {"wcrt", "cpp"};
    try {
        throw std::runtime_error(values.at(0));
    } catch (const std::exception &error) {
        return std::string(error.what()) == "wcrt" ? 0 : 1;
    }
}
