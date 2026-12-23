#include "Support/ExpectedText.h"

#include <cstdlib>
#include <fstream>
#include <sstream>

#include <gtest/gtest.h>

void CheckExpectedText(const std::string & Name, const std::string & Text)
{
    const std::string FileName = std::string(TESTS_EXPECTED_DIR) + "/" + Name + ".txt";

    const char * Update = std::getenv("MAGIC_UPDATE_EXPECTED");
    if((Update != nullptr) && (std::string(Update) == "1"))
    {
        std::ofstream File(FileName, std::ios::binary);
        for(const char Character : Text)
        {
            if(Character == '\n')
            {
                File << '\r';
            }
            File << Character;
        }
        GTEST_SKIP() << "wrote " << FileName;
    }

    std::ifstream ExpectedFile(FileName, std::ios::binary);
    ASSERT_TRUE(ExpectedFile.is_open()) << FileName << " is missing";

    std::istringstream ActualStream(Text);
    std::string Expected;
    std::string Actual;
    int LineNumber = 0;
    while(std::getline(ExpectedFile, Expected))
    {
        LineNumber++;
        if(!Expected.empty() && (Expected.back() == '\r'))
        {
            Expected.pop_back();
        }
        ASSERT_TRUE(std::getline(ActualStream, Actual)) << "the result ends before line " << LineNumber;
        ASSERT_EQ(Expected, Actual) << "first difference is in line " << LineNumber << " of " << FileName;
    }
    ASSERT_FALSE(std::getline(ActualStream, Actual)) << "the result is longer than " << FileName;
}
