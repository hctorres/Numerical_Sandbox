#ifndef NUMERICAL_SANDBOX_UTILS_UTILS_H_
#define NUMERICAL_SANDBOX_UTILS_UTILS_H_

#include<vector>
#include<cassert>

namespace numerical_sandbox {

template<typename T>
std::vector<T> linspace(T start, T stop, std::size_t num) {
    assert(start<stop);
    assert(num>1); 

    std::vector<T> v;
    for (std::size_t i = 0; i<num; ++i) {
       v.push_back(start + i*(stop-start)/(num-1));
    }
    return v;
}

}

#endif  // NUMERICAL_SANDBOX_UTILS_UTILS_H_