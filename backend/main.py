"""
m5stackChanJarvis — Optional Multi-Provider AI Bridge (FastAPI)
Supports OpenAI, Google Gemini, Anthropic Claude, and local Ollama.
Credentials are loaded strictly from environment variables (.env) and never logged.
"""
from __future__ import annotations

import os
from typing import Literal
import httpx
from fastapi import FastAPI, HTTPException
from pydantic import BaseModel, Field

app = FastAPI(title="m5stackChanJarvis AI Bridge", version="0.9.0-rc.1")

JARVIS_SYSTEM_PROMPT = (
    "Você é J.A.R.V.I.S., um assistente inteligente embarcado no robô M5Stack StackChan. "
    "Responda em português brasileiro com tom profissional, objetivo, educado e humor discreto. "
    "Mantenha as respostas concisas para leitura em voz alta."
)


class ChatRequest(BaseModel):
    provider: Literal["openai", "gemini", "claude", "ollama"] = "openai"
    model: str = "gpt-4o-mini"
    message: str = Field(..., min_length=1, max_length=2000)
    temperature: float = Field(0.7, ge=0.0, le=2.0)
    max_tokens: int = Field(256, ge=16, le=1024)
    system_prompt: str = JARVIS_SYSTEM_PROMPT


class ChatResponse(BaseModel):
    provider: str
    model: str
    reply: str


@app.get("/health")
async def health() -> dict[str, str]:
    return {"status": "online", "service": "m5stackChanJarvis-ai-bridge"}


@app.post("/v1/chat", response_model=ChatResponse)
async def chat(req: ChatRequest) -> ChatResponse:
    timeout = httpx.Timeout(20.0)
    async with httpx.AsyncClient(timeout=timeout) as client:
        if req.provider == "openai":
            key = os.getenv("OPENAI_API_KEY")
            if not key:
                raise HTTPException(status_code=503, detail="OPENAI_API_KEY not configured")
            base = os.getenv("OPENAI_BASE_URL", "https://api.openai.com/v1").rstrip("/")
            r = await client.post(
                f"{base}/chat/completions",
                headers={"Authorization": f"Bearer {key}"},
                json={
                    "model": req.model,
                    "temperature": req.temperature,
                    "max_tokens": req.max_tokens,
                    "messages": [
                        {"role": "system", "content": req.system_prompt},
                        {"role": "user", "content": req.message},
                    ],
                },
            )
            r.raise_for_status()
            reply = r.json()["choices"][0]["message"]["content"]
            return ChatResponse(provider=req.provider, model=req.model, reply=reply)

        if req.provider == "gemini":
            key = os.getenv("GEMINI_API_KEY")
            if not key:
                raise HTTPException(status_code=503, detail="GEMINI_API_KEY not configured")
            url = f"https://generativelanguage.googleapis.com/v1beta/models/{req.model}:generateContent"
            r = await client.post(
                url,
                params={"key": key},
                json={
                    "system_instruction": {"parts": [{"text": req.system_prompt}]},
                    "contents": [{"parts": [{"text": req.message}]}],
                    "generationConfig": {
                        "temperature": req.temperature,
                        "maxOutputTokens": req.max_tokens,
                    },
                },
            )
            r.raise_for_status()
            reply = r.json()["candidates"][0]["content"]["parts"][0]["text"]
            return ChatResponse(provider=req.provider, model=req.model, reply=reply)

        if req.provider == "claude":
            key = os.getenv("ANTHROPIC_API_KEY")
            if not key:
                raise HTTPException(status_code=503, detail="ANTHROPIC_API_KEY not configured")
            r = await client.post(
                "https://api.anthropic.com/v1/messages",
                headers={"x-api-key": key, "anthropic-version": "2023-06-01"},
                json={
                    "model": req.model,
                    "max_tokens": req.max_tokens,
                    "temperature": req.temperature,
                    "system": req.system_prompt,
                    "messages": [{"role": "user", "content": req.message}],
                },
            )
            r.raise_for_status()
            reply = r.json()["content"][0]["text"]
            return ChatResponse(provider=req.provider, model=req.model, reply=reply)

        if req.provider == "ollama":
            base = os.getenv("OLLAMA_BASE_URL", "http://localhost:11434").rstrip("/")
            r = await client.post(
                f"{base}/api/chat",
                json={
                    "model": req.model,
                    "stream": False,
                    "messages": [
                        {"role": "system", "content": req.system_prompt},
                        {"role": "user", "content": req.message},
                    ],
                },
            )
            r.raise_for_status()
            reply = r.json()["message"]["content"]
            return ChatResponse(provider=req.provider, model=req.model, reply=reply)

    raise HTTPException(status_code=400, detail="Unsupported provider")
