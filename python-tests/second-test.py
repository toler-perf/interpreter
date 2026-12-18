import time

start_time = time.perf_counter()

i = 1
sum_ = "qwer"
n = 5

while i < n:
    sum_ = sum_ + sum_
    i = i + 1

print(sum_)

end_time = time.perf_counter()
execution_time = (end_time - start_time) * 1000

print(f"{execution_time} мс")
