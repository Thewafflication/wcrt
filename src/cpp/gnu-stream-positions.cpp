/** @file gnu-stream-positions.cpp @brief GNU stream positioning with WCRT conversion state. */

#include <istream>
#include <ostream>

template std::istream::pos_type std::istream::tellg();
template std::istream &std::istream::seekg(std::istream::pos_type);
template std::ostream::pos_type std::ostream::tellp();
template std::ostream &std::ostream::seekp(std::ostream::pos_type);
