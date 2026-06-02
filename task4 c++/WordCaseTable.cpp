#include "WordCaseTable.h"

void CWordCaseTable::AddEntry(const std::string& nominative, const std::string& form, const std::string& caseName)
{
    if (nominative.empty() || form.empty() || caseName.empty())
        throw std::invalid_argument("Empty fields not allowed in case entry");

    CCaseEntry entry(nominative, form, caseName);
    m_formLookup[form] = std::move(entry);
}

void CWordCaseTable::LoadFromFile(const std::string& filename)
{
    std::ifstream file(filename);
    if (!file.is_open())
        throw std::runtime_error("Cannot open case table file: " + filename);

    std::string line;
    int lineNum = 0;
    int loaded = 0;
    while (std::getline(file, line))
    {
        ++lineNum;
        if (line.empty() || line[0] == '#')
            continue;

        std::istringstream iss(line);
        std::string nominative, form, caseName;
        if (!(iss >> nominative >> form >> caseName))
            throw std::runtime_error("Invalid format at line " + std::to_string(lineNum) + ": expected 3 fields");

        AddEntry(nominative, form, caseName);
        ++loaded;
    }

    if (loaded == 0)
        throw std::runtime_error("No valid entries found in file: " + filename);

    BuildWordGroups();
}

void CWordCaseTable::LoadBuiltIn()
{
    AddEntry("стол", "стол", "Именительный");
    AddEntry("стол", "стола", "Родительный");
    AddEntry("стол", "столу", "Дательный");
    AddEntry("стол", "стол", "Винительный");
    AddEntry("стол", "столом", "Творительный");
    AddEntry("стол", "столе", "Предложный");

    AddEntry("книга", "книга", "Именительный");
    AddEntry("книга", "книги", "Родительный");
    AddEntry("книга", "книге", "Дательный");
    AddEntry("книга", "книгу", "Винительный");
    AddEntry("книга", "книгой", "Творительный");
    AddEntry("книга", "книге", "Предложный");

    AddEntry("дом", "дом", "Именительный");
    AddEntry("дом", "дома", "Родительный");
    AddEntry("дом", "дому", "Дательный");
    AddEntry("дом", "дом", "Винительный");
    AddEntry("дом", "домом", "Творительный");
    AddEntry("дом", "доме", "Предложный");

    AddEntry("окно", "окно", "Именительный");
    AddEntry("окно", "окна", "Родительный");
    AddEntry("окно", "окну", "Дательный");
    AddEntry("окно", "окно", "Винительный");
    AddEntry("окно", "окном", "Творительный");
    AddEntry("окно", "окне", "Предложный");

    AddEntry("компьютер", "компьютер", "Именительный");
    AddEntry("компьютер", "компьютера", "Родительный");
    AddEntry("компьютер", "компьютеру", "Дательный");
    AddEntry("компьютер", "компьютер", "Винительный");
    AddEntry("компьютер", "компьютером", "Творительный");
    AddEntry("компьютер", "компьютере", "Предложный");

    AddEntry("программа", "программа", "Именительный");
    AddEntry("программа", "программы", "Родительный");
    AddEntry("программа", "программе", "Дательный");
    AddEntry("программа", "программу", "Винительный");
    AddEntry("программа", "программой", "Творительный");
    AddEntry("программа", "программе", "Предложный");

    AddEntry("язык", "язык", "Именительный");
    AddEntry("язык", "языка", "Родительный");
    AddEntry("язык", "языку", "Дательный");
    AddEntry("язык", "язык", "Винительный");
    AddEntry("язык", "языком", "Творительный");
    AddEntry("язык", "языке", "Предложный");

    AddEntry("задача", "задача", "Именительный");
    AddEntry("задача", "задачи", "Родительный");
    AddEntry("задача", "задаче", "Дательный");
    AddEntry("задача", "задачу", "Винительный");
    AddEntry("задача", "задачей", "Творительный");
    AddEntry("задача", "задаче", "Предложный");

    BuildWordGroups();
}

bool CWordCaseTable::FindByForm(const std::string& form, std::string& outNominative, std::string& outCase) const
{
    auto it = m_formLookup.find(form);
    if (it == m_formLookup.end())
        return false;

    outNominative = it->second.m_sNominative;
    outCase = it->second.m_sCaseName;
    return true;
}

std::vector<std::string> CWordCaseTable::GetAllNominatives() const
{
    std::vector<std::string> result;
    result.reserve(m_wordGroups.size());
    for (const auto& pair : m_wordGroups)
        result.push_back(pair.first);
    return result;
}

std::vector<std::pair<std::string, std::string>> CWordCaseTable::ProcessWords(const std::vector<std::string>& words) const
{
    std::vector<std::pair<std::string, std::string>> result;
    result.reserve(words.size());

    for (const auto& word : words)
    {
        std::string trimmed = word;

        auto trimStart = trimmed.find_first_not_of(" \t\r\n");
        if (trimStart == std::string::npos)
            continue;
        auto trimEnd = trimmed.find_last_not_of(" \t\r\n");
        trimmed = trimmed.substr(trimStart, trimEnd - trimStart + 1);

        if (trimmed.empty())
            continue;

        std::string nominative, caseName;
        if (FindByForm(trimmed, nominative, caseName))
            result.emplace_back(nominative, caseName);
        else
            result.emplace_back(trimmed, "Неизвестный падеж");
    }

    return result;
}

void CWordCaseTable::ProcessFile(const std::string& inputFile, const std::string& outputFile)
{
    std::ifstream inFile(inputFile);
    if (!inFile.is_open())
        throw std::runtime_error("Cannot open input file: " + inputFile);

    std::vector<std::string> words;
    std::string line;
    while (std::getline(inFile, line))
        words.push_back(line);

    if (words.empty())
        throw std::runtime_error("Input file is empty: " + inputFile);

    auto results = ProcessWords(words);

    std::ofstream outFile(outputFile);
    if (!outFile.is_open())
        throw std::runtime_error("Cannot create output file: " + outputFile);

    for (const auto& result : results)
        outFile << result.first << " (" << result.second << ")\n";
}

void CWordCaseTable::Clear()
{
    m_formLookup.clear();
    m_wordGroups.clear();
}

void CWordCaseTable::BuildWordGroups()
{
    m_wordGroups.clear();
    for (const auto& pair : m_formLookup)
    {
        const auto& entry = pair.second;
        m_wordGroups[entry.m_sNominative].push_back(entry);
    }
}
