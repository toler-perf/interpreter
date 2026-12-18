import time

start_time = time.perf_counter()

i = 1
sum_ = 0
n = 1000000

while i < n:
    sum_ = sum_ + 1 / i
    i = i + 1

if sum_ > 7:
    print(sum_)
else:
    print(0)

end_time = time.perf_counter()
execution_time = (end_time - start_time) * 1000

print(f"{execution_time} мс")
