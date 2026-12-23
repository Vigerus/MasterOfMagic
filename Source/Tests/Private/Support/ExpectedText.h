#ifndef TESTS_EXPECTED_TEXT_H
#define TESTS_EXPECTED_TEXT_H

#include <string>

// Compares with Source/Tests/Expected/<Name>.txt, line by line. With MAGIC_UPDATE_EXPECTED=1 in the environment it writes the file.
void CheckExpectedText(const std::string & Name, const std::string & Text);

#endif // TESTS_EXPECTED_TEXT_H
