
FROM python:3.12-slim

RUN apt-get update && apt-get install -y gcc \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY backend/requirements.txt ./backend/requirements.txt

RUN pip install --no-cache-dir -r backend/requirements.txt

COPY backend ./backend
COPY frontend ./frontend

RUN gcc -O2 -Wall \
    -o /app/backend/dna_matcher.exe \
    /app/backend/dna_matcher.c

WORKDIR /app/backend

EXPOSE 10000

CMD ["python", "app.py"]
