#include "common.hpp"

#include <charconv>
#include <cctype>
#include <system_error>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace wf {

std::string read_file(const std::string& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Cannot open input file: " + path);
    }

    std::ostringstream buffer;
    buffer << input.rdbuf();
    if (!input.good() && !input.eof()) {
        throw std::runtime_error("Failed to read input file: " + path);
    }

    return buffer.str();
}

std::vector<std::string> extract_words(const std::string& text) {
    std::vector<std::string> words;
    std::string current_word;

    for (unsigned char ch : text) {
        if (std::isalnum(ch) != 0) {
            current_word.push_back(static_cast<char>(std::tolower(ch)));
        } else if (!current_word.empty()) {
            words.push_back(current_word);
            current_word.clear();
        }
    }

    if (!current_word.empty()) {
        words.push_back(current_word);
    }

    return words;
}

FrequencyMap count_words(const std::vector<std::string>& words) {
    return count_words_range(words, 0, words.size());
}

FrequencyMap count_words_range(const std::vector<std::string>& words, std::size_t begin, std::size_t end) {
    FrequencyMap frequencies;

    if (begin > end || end > words.size()) {
        throw std::out_of_range("Invalid word range for counting");
    }

    for (std::size_t index = begin; index < end; ++index) {
        ++frequencies[words[index]];
    }

    return frequencies;
}

void merge_frequencies(FrequencyMap& target, const FrequencyMap& source) {
    for (const auto& [word, count] : source) {
        target[word] += count;
    }
}

void write_frequencies(const FrequencyMap& frequencies, std::ostream& output) {
    for (const auto& [word, count] : frequencies) {
        output << word << ' ' << count << '\n';
    }
}

void write_frequencies(const FrequencyMap& frequencies, const std::string& output_path) {
    std::ofstream output(output_path);
    if (!output) {
        throw std::runtime_error("Cannot open output file: " + output_path);
    }

    write_frequencies(frequencies, output);

    if (!output) {
        throw std::runtime_error("Failed to write output file: " + output_path);
    }
}

std::string serialize_words_range(const std::vector<std::string>& words, std::size_t begin, std::size_t end) {
    if (begin > end || end > words.size()) {
        throw std::out_of_range("Invalid word range for serialization");
    }

    std::ostringstream buffer;
    for (std::size_t index = begin; index < end; ++index) {
        buffer << words[index] << '\n';
    }
    return buffer.str();
}

std::vector<std::string> deserialize_words(const std::string& serialized_words) {
    std::vector<std::string> words;
    std::istringstream input(serialized_words);
    std::string word;

    while (std::getline(input, word)) {
        if (!word.empty()) {
            words.push_back(word);
        }
    }

    return words;
}

std::string serialize_frequencies(const FrequencyMap& frequencies) {
    std::ostringstream buffer;
    write_frequencies(frequencies, buffer);
    return buffer.str();
}

FrequencyMap deserialize_frequencies(const std::string& serialized_frequencies) {
    return deserialize_frequencies(std::string_view(serialized_frequencies));
}

FrequencyMap deserialize_frequencies(std::string_view serialized_frequencies) {
    FrequencyMap frequencies;
    std::size_t position = 0;

    while (position < serialized_frequencies.size()) {
        const std::size_t space_position = serialized_frequencies.find(' ', position);
        if (space_position == std::string_view::npos || space_position == position) {
            throw std::runtime_error("Failed to deserialize frequency data");
        }

        const std::size_t line_end_position = serialized_frequencies.find('\n', space_position + 1);
        const std::size_t count_end_position =
            (line_end_position == std::string_view::npos) ? serialized_frequencies.size() : line_end_position;

        if (count_end_position == space_position + 1) {
            throw std::runtime_error("Failed to deserialize frequency data");
        }

        long long count = 0;
        const char* count_begin = serialized_frequencies.data() + static_cast<std::ptrdiff_t>(space_position + 1);
        const char* count_end = serialized_frequencies.data() + static_cast<std::ptrdiff_t>(count_end_position);
        const auto [parsed_end, error_code] = std::from_chars(count_begin, count_end, count);
        if (error_code != std::errc() || parsed_end != count_end) {
            throw std::runtime_error("Failed to deserialize frequency data");
        }

        const std::string word(serialized_frequencies.substr(position, space_position - position));
        frequencies[word] += count;

        position = (line_end_position == std::string_view::npos)
            ? serialized_frequencies.size()
            : line_end_position + 1;
    }

    return frequencies;
}

}  // namespace wf
