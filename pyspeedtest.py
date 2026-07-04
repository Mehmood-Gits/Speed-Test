import multiprocessing
import msvcrt
import time
CHUNK = 20_000_000
def count_worker(stop_flag, result_slot, index):
    local_count = 0
    while not stop_flag.value:
        for _ in range(CHUNK):
            local_count += 1
    result_slot[index] = local_count
def run_benchmark(duration_seconds=None):
    infinite = duration_seconds is None or duration_seconds <= 0
    num_workers = multiprocessing.cpu_count()
    stop_flag = multiprocessing.Value('b', 0)
    results = multiprocessing.Array('q', num_workers)
    processes = [
        multiprocessing.Process(target=count_worker, args=(stop_flag, results, i))
        for i in range(num_workers)
    ]
    start = time.perf_counter()
    for p in processes:
        p.start()
    stopped_by_esc = False
    while True:
        if msvcrt.kbhit():
            ch = msvcrt.getch()
            if ch == b'\x1b':
                stopped_by_esc = True
                stop_flag.value = 1
                break
        if not infinite:
            elapsed_so_far = time.perf_counter() - start
            if elapsed_so_far >= duration_seconds:
                stop_flag.value = 1
                break
        time.sleep(0.001)
    for p in processes:
        p.join()
    elapsed = time.perf_counter() - start
    total = sum(results)
    print(f"Stopped by: {'ESC key' if stopped_by_esc else 'time limit'}")
    print(f"Total time run: {elapsed:.4f} seconds")
    print(f"CPU cores used: {num_workers}")
    print(f"Total numbers counted: {total}")
if __name__ == "__main__":
    try:
        user_input = input("Enter duration in seconds to run (enter 0 for infinite): ")
        duration = float(user_input)
    except ValueError:
        duration = 0
    run_benchmark(duration)