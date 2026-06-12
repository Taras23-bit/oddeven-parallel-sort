FROM python:3.12-slim

# OpenMPI — реалізація стандарту MPI, потрібна для mpi4py
RUN apt-get update && apt-get install -y --no-install-recommends \
        openmpi-bin libopenmpi-dev build-essential \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY requirements.txt .
RUN pip install --no-cache-dir -r requirements.txt

COPY . .

# Дозволити mpirun працювати від root усередині контейнера
ENV OMPI_ALLOW_RUN_AS_ROOT=1 \
    OMPI_ALLOW_RUN_AS_ROOT_CONFIRM=1

# За замовчуванням — наскрізний прогін на 4 процесах із перевіркою
CMD ["mpirun", "--oversubscribe", "-np", "4", \
     "python", "src/oddeven_sort.py", "--size", "1000000", "--check"]
