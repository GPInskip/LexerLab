#ifndef IVECTOR_H
#define IVECTOR_H

template <typename T>
class IVector {
public:
    using size_type = decltype(sizeof(0));
    using iterator = T*;
    using const_iterator = const T*;

private:
    T* data_;
    size_type size_;
    size_type capacity_;

public:
    IVector() : data_(nullptr), size_(0), capacity_(0) {}

    explicit IVector(size_type new_sz) : data_(nullptr), size_(new_sz), capacity_(0) {
        if (new_sz > 0) {
            capacity_ = size_ + 16;
            data_ = new T[capacity_];
        }
    }

    ~IVector() { delete[] data_; }

    IVector(const IVector&) = delete;
    IVector& operator=(const IVector&) = delete;

    void push_back(const T& value) {
        if (size_ == capacity_) grow();
        data_[size_++] = value;
    }

    T& operator[](size_type i) { return data_[i]; }
    const T& operator[](size_type i) const { return data_[i]; }

    size_type size() const { return size_; }

    iterator begin() { return data_; }
    iterator end() { return data_ + size_; }

    const_iterator begin() const { return data_; }
    const_iterator end() const { return data_ + size_; }

private:

    void grow() {
        size_type newCap = (capacity_ == 0) ? 16 : capacity_ * 2;
        T* nd = new T[newCap];
        for (size_type i = 0; i < size_; i++) { nd[i] = data_[i]; }
        delete[] data_;
        data_ = nd;
        capacity_ = newCap;
    }

};

#endif
