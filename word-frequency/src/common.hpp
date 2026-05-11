#ifndef WORD_FREQUENCY_COMMON_HPP
#define WORD_FREQUENCY_COMMON_HPP

#include <cstddef>
#include <iosfwd>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace wf {

using FrequencyMap = std::map<std::string, long long>;

std::string read_file(const std::string& path);
std::vector<std::string> extract_words(const std::string& text);
FrequencyMap count_words(const std::vector<std::string>& words);
FrequencyMap count_words_range(const std::vector<std::string>& words, std::size_t begin, std::size_t end);
void merge_frequencies(FrequencyMap& target, const FrequencyMap& source);
void write_frequencies(const FrequencyMap& frequencies, std::ostream& output);
void write_frequencies(const FrequencyMap& frequencies, const std::string& output_path);
std::string serialize_words_range(const std::vector<std::string>& words, std::size_t begin, std::size_t end);
std::vector<std::string> deserialize_words(const std::string& serialized_words);
std::string serialize_frequencies(const FrequencyMap& frequencies);
FrequencyMap deserialize_frequencies(std::string_view serialized_frequencies);
FrequencyMap deserialize_frequencies(const std::string& serialized_frequencies);

}  // namespace wf

#endif
