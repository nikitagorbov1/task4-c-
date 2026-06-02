#pragma once
#include <string>
#include <map>
#include <vector>
#include <algorithm>
#include <stdexcept>
#include <sstream>
#include <fstream>
#include <set>

struct CCaseEntry
{
    std::string m_sNominative;
    std::string m_sWordForm;
    std::string m_sCaseName;

    CCaseEntry() = default;
    CCaseEntry(const std::string& nom, const std::string& form, const std::string& cn)
        : m_sNominative(nom), m_sWordForm(form), m_sCaseName(cn) {}
};

class CWordCaseTable
{
public:
    void LoadFromFile(const std::string& filename);
    void LoadBuiltIn();

    void AddEntry(const std::string& nominative, const std::string& form, const std::string& caseName);

    bool FindByForm(const std::string& form, std::string& outNominative, std::string& outCase) const;

    std::vector<std::string> GetAllNominatives() const;

    void ProcessFile(const std::string& inputFile, const std::string& outputFile);

    std::vector<std::pair<std::string, std::string>> ProcessWords(const std::vector<std::string>& words) const;

    size_t GetEntryCount() const { return m_formLookup.size(); }
    size_t GetWordCount() const { return m_wordGroups.size(); }

    void Clear();

private:
    void BuildWordGroups();

    std::map<std::string, CCaseEntry> m_formLookup;

    std::map<std::string, std::vector<CCaseEntry>> m_wordGroups;
};
