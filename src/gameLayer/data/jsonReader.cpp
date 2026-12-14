#include "jsonReader.h"
#include <fstream>

Json ReadJsonList(const std::string &path)
{
    std::ifstream file(path);
    if (!file)
    {
        throw std::runtime_error("cannot open " + path);
    }

    Json list;
    try
    {
        list = Json::parse(file);
    }
    catch (const std::exception &error)
    {
        throw std::runtime_error(path + ": " + error.what());
    }
    if (!list.is_array())
    {
        throw std::runtime_error(path + ": the file must be a list [ ... ]");
    }
    return list;
}

void CheckFields(const Json &data, const std::set<std::string> &allowed)
{
    if (!data.is_object())
    {
        throw std::runtime_error("expected a block { ... }");
    }
    for (const auto &field : data.items())
    {
        if (allowed.count(field.key()) == 0)
        {
            throw std::runtime_error("unknown field \"" + field.key() + "\"");
        }
    }
}

int ReadNumber(const Json &data, const char *field)
{
    const Json &number = data.at(field);
    if (!number.is_number_integer())
    {
        throw std::runtime_error(std::string(field) + " must be a whole number");
    }
    return number.get<int>();
}

int ReadPositiveNumber(const Json &data, const char *field)
{
    int number = ReadNumber(data, field);
    if (number <= 0)
    {
        throw std::runtime_error(std::string(field) + " must be more than 0");
    }
    return number;
}

std::string DescribePlace(const std::string &path, int number, const Json &data)
{
    std::string place = path + ", entry " + std::to_string(number);
    if (data.is_object() && data.contains("id") && data["id"].is_string())
    {
        place += " (" + data["id"].get<std::string>() + ")";
    }
    return place;
}
