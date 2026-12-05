# JARVIS Optional Multi-Provider AI Backend (FastAPI)

Este backend é **100% opcional** e não é necessário para o funcionamento dos recursos originais do StackChan ou do Avatar Engine JARVIS.

## Execução Local

```bash
cd backend
python3 -m venv .venv
source .venv/bin/activate
pip install -r requirements.txt
cp .env.example .env
# Edite .env com a(s) chave(s) do(s) provedor(es) desejado(s)
uvicorn main:app --host 0.0.0.0 --port 8080
```

## Endpoints
- `GET /health` — Verificação de status.
- `POST /v1/chat` — Proxy unificado para `openai`, `gemini`, `claude` e `ollama`.
