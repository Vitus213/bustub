//===----------------------------------------------------------------------===//
//
//                         BusTub
//
// count_min_sketch.cpp
//
// Identification: src/primer/count_min_sketch.cpp
//
// Copyright (c) 2015-2025, Carnegie Mellon University Database Group
//
//===----------------------------------------------------------------------===//

#include "primer/count_min_sketch.h"

#include <stdexcept>
#include <string>

namespace bustub {

/**
 * Constructor for the count-min sketch.
 *
 * @param width The width of the sketch matrix.
 * @param depth The depth of the sketch matrix.
 * @throws std::invalid_argument if width or depth are zero.
 */
template <typename KeyType>
CountMinSketch<KeyType>::CountMinSketch(uint32_t width, uint32_t depth)
    : width_(width), depth_(depth), row_mutexes_(static_cast<size_t>(depth)) {
  /** @TODO(student) Implement this function! */
  /** @fall2025 PLEASE DO NOT MODIFY THE FOLLOWING */
  if (width_ <= 0 || depth_ <= 0) {
    throw std::invalid_argument("Width and depth must be greater than zero.");
  }
  counters_ = std::vector<std::vector<uint32_t>>(depth_, std::vector<uint32_t>(width_, 0));
  // row_mutexes_ = std::vector<std::mutex>(static_cast<size_t>(depth_));
  //  Initialize seeded hash functions
  hash_functions_.reserve(depth_);
  for (size_t i = 0; i < depth_; i++) {
    hash_functions_.push_back(this->HashFunction(i));
  }
}

template <typename KeyType>
CountMinSketch<KeyType>::CountMinSketch(CountMinSketch &&other) noexcept : width_(other.width_), depth_(other.depth_) {
  /** @TODO(student) Implement this function! */
  // 完善移动构造函数
  // 强制转换成右值引用
  counters_ = std::move(other.counters_);
  hash_functions_ = std::move(other.hash_functions_);
  row_mutexes_ = std::move(other.row_mutexes_);
  hash_functions_.clear();  // 确保是空的
  for (uint32_t i = 0; i < depth_; ++i) {
    hash_functions_.emplace_back(HashFunction(i));
  }
  other.width_ = 0;
  other.depth_ = 0;
  other.counters_.clear();
  other.hash_functions_.clear();
  other.row_mutexes_.clear();
}

template <typename KeyType>
auto CountMinSketch<KeyType>::operator=(CountMinSketch &&other) noexcept -> CountMinSketch & {
  // /** @TODO(student) Implement this function! */
  if (this != &other) {
    width_ = other.width_;
    depth_ = other.depth_;
    counters_ = std::move(other.counters_);
    hash_functions_ = std::move(other.hash_functions_);
    row_mutexes_ = std::move(other.row_mutexes_);
    hash_functions_.clear();  // 清空可能存在的旧哈希函数（虽然移动赋值前通常为空）
    for (uint32_t i = 0; i < depth_; ++i) {
      // 这里调用的 HashFunction(i) 是当前对象 (cms2) 的成员方法
      // 它返回的 lambda 捕获的是 cms2 的 `this` 指针，而不是 cms1 的
      hash_functions_.emplace_back(HashFunction(i));
    }
    other.width_ = 0;
    other.depth_ = 0;
  }
  return *this;
}

template <typename KeyType>
void CountMinSketch<KeyType>::Insert(const KeyType &item) {
  /** @TODO(student) Implement this function! */
  /*
    记录items
    对每一行计算哈希值然后对应位置加一
    Count一下这个元素然后判断把他丢到堆里面
  */
  for (size_t i = 0; i < depth_; i++) {
    std::lock_guard<std::mutex> lock(row_mutexes_[i]);
    size_t hash_value = hash_functions_[i](item);
    counters_[i][hash_value]++;
  }
}

template <typename KeyType>
void CountMinSketch<KeyType>::Merge(const CountMinSketch<KeyType> &other) {
  if (width_ != other.width_ || depth_ != other.depth_) {
    throw std::invalid_argument("Incompatible CountMinSketch dimensions for merge.");
  }
  /** @TODO(student) Implement this function! */
  for (size_t i = 0; i < depth_; i++) {
    for (size_t j = 0; j < width_; j++) {
      counters_[i][j] += other.counters_[i][j];
    }
  }
}

template <typename KeyType>
auto CountMinSketch<KeyType>::Count(const KeyType &item) const -> uint32_t {
  uint32_t min_count = UINT32_MAX;
  for (size_t i = 0; i < depth_; i++) {
    size_t hash_value = hash_functions_[i](item);
    min_count = std::min(min_count, counters_[i][hash_value]);
  }
  return min_count;
}

template <typename KeyType>
void CountMinSketch<KeyType>::Clear() {
  /** @TODO(student) Implement this function! */
  for (size_t i = 0; i < depth_; i++) {
    for (size_t j = 0; j < width_; j++) {
      counters_[i][j] = 0;
    }
  }
  while (!topk_min_heap_.empty()) {
    topk_min_heap_.pop();
  }
}

template <typename KeyType>
auto CountMinSketch<KeyType>::TopK(uint16_t k, const std::vector<KeyType> &candidates)
    -> std::vector<std::pair<KeyType, uint32_t>> {
  /** @TODO(student) Implement this function! */
  // 计算每个候选项的count然后放入最大堆
  // 返回堆顶的前k个元素
  std::lock_guard<std::mutex> lock(topk_mutex_);

  for (const auto &item : candidates) {
    uint32_t count_value = Count(item);
    // std:: cout<<"item="<<item<<", count="<<count_value<<std::endl;
    if (topk_min_heap_.size() < k) {
      topk_min_heap_.emplace(item, count_value);
    } else if (count_value > topk_min_heap_.top().second) {
      // std::cout<<"pop item="<<topk_min_heap_.top().first<<", count="<<topk_min_heap_.top().second<<std::endl;
      topk_min_heap_.pop();
      topk_min_heap_.emplace(item, count_value);
    }
  }
  std::vector<std::pair<KeyType, uint32_t>> result;
  result.reserve(topk_min_heap_.size());
  while (!topk_min_heap_.empty()) {
    result.push_back(topk_min_heap_.top());
    topk_min_heap_.pop();
  }
  std::sort(result.begin(), result.end(), [](const auto &a, const auto &b) {
    return a.second > b.second;  // 降序排序
  });

  return result;
}

// Explicit instantiations for all types used in tests
template class CountMinSketch<std::string>;
template class CountMinSketch<int64_t>;  // For int64_t tests
template class CountMinSketch<int>;      // This covers both int and int32_t
}  // namespace bustub
