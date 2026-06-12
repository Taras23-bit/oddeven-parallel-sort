NP ?= 4
SIZE ?= 1000000
PROCS ?= 1 2 4 8

.PHONY: install run check test bench profile docker-run docker-bench clean

install:
	pip install -r requirements.txt

run:
	mpirun --oversubscribe -np $(NP) python src/oddeven_sort.py --size $(SIZE)

check:
	mpirun --oversubscribe -np $(NP) python src/oddeven_sort.py --size $(SIZE) --check

test:
	pytest -v

bench:
	SIZE=$(SIZE) PROCS="$(PROCS)" bash scripts/bench.sh

profile:
	mpirun --oversubscribe -np $(NP) python src/profile_phases.py --size $(SIZE)

docker-run:
	docker compose run --rm oddeven

docker-bench:
	docker compose run --rm bench

clean:
	rm -f results.csv
	find . -type d -name __pycache__ -prune -exec rm -rf {} +
	rm -rf .pytest_cache
