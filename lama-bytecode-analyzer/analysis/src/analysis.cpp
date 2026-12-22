#include "analyzer/analysis.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <span>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

#include <boost/unordered/unordered_flat_set.hpp>

namespace analyzer {
namespace {

class InstructionLayout {
 public:
  explicit InstructionLayout(const lama::Bytecode& code);

  // visit(offset, length) receives the byte range of each reachable instruction and eligible pair.
  template <typename Visitor>
  void ForEachSequence(Visitor visit) const;

 private:
  std::vector<bool> starts_;
  std::vector<bool> breaks_;  // Entry, branch target, return address or start of an unreachable gap.
};

InstructionLayout::InstructionLayout(const lama::Bytecode& code) {
  const auto size = code.Bytes().size();
  if (!std::in_range<std::uint32_t>(size)) {
    throw std::length_error("analysis requires a code section smaller than 4 GiB");
  }
  starts_.resize(size);
  breaks_.resize(size);

  std::vector<std::uint32_t> pending;
  const auto enqueue = [&](std::size_t offset) {
    if (!starts_[offset]) {
      starts_[offset] = true;
      pending.push_back(static_cast<std::uint32_t>(offset));
    }
  };
  const auto label = [&](std::size_t offset) {
    // A backward edge can split an already visited sequence.
    breaks_[offset] = true;
    enqueue(offset);
  };

  code.ForEachEntry(label);
  while (!pending.empty()) {
    const auto offset = pending.back();
    pending.pop_back();

    const auto instruction = code.Read(offset);
    if (instruction.target) {
      label(*instruction.target);
    }
    switch (instruction.continuation) {
      case lama::Continuation::Fallthrough:
        enqueue(instruction.end);
        break;
      case lama::Continuation::ReturnAddress:
        label(instruction.end);
        break;
      case lama::Continuation::None:
        if (instruction.end < breaks_.size()) {
          breaks_[instruction.end] = true;
        }
        break;
    }
  }
}

template <typename Visitor>
void InstructionLayout::ForEachSequence(Visitor visit) const {
  static_assert(requires(std::uint32_t offset) { visit(offset, std::uint32_t{}); }, "Expected visit(offset, length)");

  std::uint32_t previous = 0;
  for (std::uint32_t start = 0; start < starts_.size();) {
    if (!starts_[start]) {
      ++start;
      continue;
    }

    auto end = start + 1;
    while (end < starts_.size() && !starts_[end] && !breaks_[end]) {
      ++end;
    }

    visit(start, end - start);
    if (!breaks_[start]) {
      visit(previous, end - previous);
    }
    previous = start;
    start = end;
  }
}

struct Entry {
  std::uint32_t offset;
  std::uint32_t length;
  std::uint32_t count;

  std::string_view View(std::span<const std::byte> bytes) const noexcept;
};

std::string_view Entry::View(std::span<const std::byte> bytes) const noexcept {
  return {reinterpret_cast<const char*>(bytes.data() + offset), length};
}

std::vector<Entry> Count(std::span<const std::byte> bytes, const InstructionLayout& layout) {
  std::vector<Entry> entries;
  const auto view = [&entries, bytes](std::uint32_t index) { return entries[index].View(bytes); };
  auto hash = [&view](std::uint32_t index) { return std::hash<std::string_view>{}(view(index)); };
  auto equal = [&view](std::uint32_t left, std::uint32_t right) { return view(left) == view(right); };
  boost::unordered_flat_set<std::uint32_t, decltype(hash), decltype(equal)> indices(0, hash, equal);

  layout.ForEachSequence([&](std::uint32_t offset, std::uint32_t length) {
    // Each byte belongs to one instruction and at most two pairs. For n bytes,
    // at most 3n/4 keys have length >= 4, plus at most 256 + 256^2 + 256^3 shorter keys.
    const auto index = static_cast<std::uint32_t>(entries.size());
    entries.push_back({offset, length, 1});
    const auto [position, inserted] = indices.insert(index);
    if (!inserted) {
      entries.pop_back();
      ++entries[*position].count;
    }
  });
  return entries;
}

void SortByFrequency(std::span<Entry> entries, std::span<const std::byte> bytes) {
  std::ranges::sort(entries, [bytes](const Entry& left, const Entry& right) {
    return left.count != right.count ? left.count > right.count : left.View(bytes) < right.View(bytes);
  });
}

}  // namespace

void Analyze(const lama::Bytecode& code, FrequencyCallback on_frequency) {
  const auto bytes = code.Bytes();
  auto entries = Count(bytes, InstructionLayout(code));
  SortByFrequency(entries, bytes);
  for (const auto& entry : entries) {
    on_frequency(bytes.subspan(entry.offset, entry.length), entry.count);
  }
}

}  // namespace analyzer
