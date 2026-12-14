#pragma once
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>

using Json = nlohmann::json;

Json ReadJsonList(const std::string &path);
void CheckFields(const Json &data, const std::set<std::string> &allowed);
int ReadNumber(const Json &data, const char *field);
int ReadPositiveNumber(const Json &data, const char *field);
std::string DescribePlace(const std::string &path, int number, const Json &data);

template <typename Type>
Type FindName(const std::string &name, const std::string &field, const std::map<std::string, Type> &names)
{
    auto found = names.find(name);
    if (found == names.end())
    {
        throw std::runtime_error("unknown " + field + " \"" + name + "\"");
    }
    return found->second;
}

template <typename Type>
Type ReadName(const Json &data, const char *field, const std::map<std::string, Type> &names)
{
    return FindName(data.at(field).get<std::string>(), field, names);
}

template <typename Type>
std::vector<Type> ReadNameList(const Json &list, const std::string &field, const std::map<std::string, Type> &names)
{
    std::vector<Type> values;
    for (const std::string &name : list.get<std::vector<std::string>>())
    {
        values.push_back(FindName(name, field, names));
    }
    if (values.empty())
    {
        throw std::runtime_error(field + " list is empty");
    }
    return values;
}

template <typename Type>
std::vector<Type> ReadTable(const std::string &path, Type (*readEntry)(const Json &))
{
    std::vector<Type> entries;
    for (const Json &data : ReadJsonList(path))
    {
        try
        {
            entries.push_back(readEntry(data));
        }
        catch (const std::exception &error)
        {
            int number = static_cast<int>(entries.size()) + 1;
            throw std::runtime_error(DescribePlace(path, number, data) + ": " + error.what());
        }
    }
    return entries;
}

template <typename Type, typename Id>
std::vector<Type> SortById(const std::vector<Type> &entries, const std::map<std::string, Id> &names)
{
    std::vector<Type> sorted(names.size());
    std::set<Id> added;
    for (const Type &entry : entries)
    {
        if (!added.insert(entry.id).second)
        {
            throw std::runtime_error("\"" + entry.name + "\" uses an id that is already taken");
        }
        sorted[static_cast<int>(entry.id)] = entry;
    }
    for (const auto &name : names)
    {
        if (added.count(name.second) == 0)
        {
            throw std::runtime_error("no data for " + name.first);
        }
    }
    return sorted;
}
