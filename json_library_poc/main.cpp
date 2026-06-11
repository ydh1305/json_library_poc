#include <iostream>
#include <fstream>
#include <string>
#include <unordered_map>
#include <stdexcept>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

// Convert any JSON value to std::string regardless of type
static std::string json_value_to_string(const json& val)
{
    if (val.is_string())  return val.get<std::string>();
    if (val.is_number())  return val.dump();
    if (val.is_boolean()) return val.get<bool>() ? "true" : "false";
    if (val.is_null())    return "null";
    return val.dump(); // object/array -> serialized JSON string
}

// Flatten top-level object into unordered_map<string,string> (1 level deep)
static std::unordered_map<std::string, std::string> json_to_flat_map(const json& j)
{
    if (!j.is_object())
        throw std::invalid_argument("Root JSON is not an object.");

    std::unordered_map<std::string, std::string> result;
    for (auto& [key, val] : j.items())
        result[key] = json_value_to_string(val);
    return result;
}

// Recursively flatten nested objects using "parent.child" dot-notation keys
static void flatten_recursive(const json& j,
                               const std::string& prefix,
                               std::unordered_map<std::string, std::string>& out)
{
    for (auto& [key, val] : j.items())
    {
        std::string full_key = prefix.empty() ? key : prefix + "." + key;
        if (val.is_object())
            flatten_recursive(val, full_key, out);
        else
            out[full_key] = json_value_to_string(val);
    }
}

// ---------------------------------------------------------
// Demo 1: Using JSON as string
// ---------------------------------------------------------
static void demo_string_usage(const json& root)
{
    std::cout << "=== [1] JSON -> string usage ===\n";

    // Entire JSON as a pretty-printed string
    std::string pretty = root.dump(4);
    std::cout << "[pretty-print]\n" << pretty << "\n\n";

    // Extract individual fields with explicit types
    std::string name   = root.at("name").get<std::string>();
    int         age    = root.at("age").get<int>();
    double      score  = root.at("score").get<double>();
    bool        active = root.at("is_active").get<bool>();

    std::cout << "name   = " << name   << "\n";
    std::cout << "age    = " << age    << "\n";
    std::cout << "score  = " << score  << "\n";
    std::cout << "active = " << (active ? "true" : "false") << "\n";

    // Iterate over a JSON array
    std::cout << "tags   = ";
    for (const auto& tag : root.at("tags"))
        std::cout << tag.get<std::string>() << " ";
    std::cout << "\n";

    // Access nested object
    std::string city = root["address"]["city"].get<std::string>();
    std::cout << "city   = " << city << "\n\n";
}

// ---------------------------------------------------------
// Demo 2: JSON -> unordered_map (1-level flat)
// ---------------------------------------------------------
static void demo_map_usage(const json& root)
{
    std::cout << "=== [2] JSON -> unordered_map<string,string> (1-level) ===\n";

    auto flat = json_to_flat_map(root);
    for (const auto& [k, v] : flat)
        std::cout << "  [" << k << "] = " << v << "\n";

    if (flat.count("name"))
        std::cout << "\nflat[\"name\"] = " << flat.at("name") << "\n";

    std::cout << "\n";
}

// ---------------------------------------------------------
// Demo 3: JSON -> unordered_map (deep, dot-notation keys)
// ---------------------------------------------------------
static void demo_deep_map_usage(const json& root)
{
    std::cout << "=== [3] JSON -> unordered_map<string,string> (recursive flatten) ===\n";

    std::unordered_map<std::string, std::string> deep;
    flatten_recursive(root, "", deep);

    for (const auto& [k, v] : deep)
        std::cout << "  [" << k << "] = " << v << "\n";

    std::cout << "\n";
}

// ---------------------------------------------------------
// Demo 4: Modify JSON and re-serialize
// ---------------------------------------------------------
static void demo_modify_and_serialize(json root)
{
    std::cout << "=== [4] Modify JSON and re-serialize ===\n";

    root["age"] = 31;
    root["address"]["city"] = "Busan";
    root["tags"].push_back("manager");

    std::cout << root.dump(4) << "\n\n";
}

int main()
{
    json root;
    {
        std::ifstream ifs("sample.json");
        if (!ifs.is_open())
        {
            std::cerr << "[warn] sample.json not found, using inline JSON.\n\n";
            constexpr auto inline_json = R"({
                "name": "Alice",
                "age": 30,
                "email": "alice@example.com",
                "is_active": true,
                "score": 98.5,
                "tags": ["developer", "architect", "reviewer"],
                "address": {"city": "Seoul", "zip": "04524"},
                "metadata": {"created_at": "2026-06-11", "version": "1.0", "source": "internal"}
            })";
            root = json::parse(inline_json);
        }
        else
        {
            ifs >> root;
        }
    }

    demo_string_usage(root);
    demo_map_usage(root);
    demo_deep_map_usage(root);
    demo_modify_and_serialize(root);

    return 0;
}
