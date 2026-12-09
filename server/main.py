
import os
import json
import secrets
from contextlib import asynccontextmanager
from fastapi import FastAPI, HTTPException, Header, Depends
from pydantic import BaseModel, Field
from openai import OpenAI
from dotenv import load_dotenv

load_dotenv()


@asynccontextmanager
async def lifespan(app):
    # Printed once the server is ready, so it's obvious in the terminal.
    print("")
    print("=" * 52)
    print("  CYBER BUDDY SERVER IS RUNNING")
    print("  Waiting for messages from the ESP32...")
    print("  Keep this window open. Press Ctrl+C to stop.")
    print("=" * 52)
    print("", flush=True)
    yield
    print("Cyber Buddy server stopped.", flush=True)


app = FastAPI(title="Cyber Buddy Backend", lifespan=lifespan)

EMOTIONS = [
    "NEUTRAL", "HAPPY", "SAD", "ANGRY",
    "CURIOUS", "SURPRISED", "CONFUSED",
    "EXCITED", "EMPATHETIC"
]

MAX_MESSAGE_LENGTH = 500


class ChatRequest(BaseModel):
    message: str = Field(min_length=1, max_length=MAX_MESSAGE_LENGTH)


def verify_robot_token(x_robot_token: str | None = Header(default=None)):
    """Only clients that send the shared ROBOT_TOKEN may use protected endpoints."""
    expected = os.getenv("ROBOT_TOKEN")

    if not expected:
        # Fail closed: never run unprotected because the token was forgotten.
        raise HTTPException(
            status_code=503,
            detail="ROBOT_TOKEN is not set on the server"
        )

    if not x_robot_token or not secrets.compare_digest(x_robot_token, expected):
        raise HTTPException(status_code=401, detail="Invalid or missing robot token")


def get_ai_client():
    key = os.getenv("OPENROUTER_API_KEY")

    if not key:
        raise HTTPException(
            status_code=503,
            detail="OpenRouter API key is missing"
        )

    # Free models sometimes hang. Give up on one attempt after 12 s and retry
    # once, so the worst case (~25 s) stays under the ESP32's 30 s timeout.
    return OpenAI(
        api_key=key,
        base_url="https://openrouter.ai/api/v1",
        timeout=12.0,
        max_retries=1
    )

@app.get("/")
def home():
    return {"message": "Cyber Buddy Backend is running!"}

@app.get("/health")
def health():
    return {"status": "online"}

@app.post("/chat", dependencies=[Depends(verify_robot_token)])
def chat(request: ChatRequest):

    client = get_ai_client()
    print(f"ESP32 says: {request.message}", flush=True)

    system_prompt = """
    You are the AI brain of Cyber Buddy, a friendly robot.

    Reply naturally and conversationally.

    Return ONLY valid JSON in this exact format:
    {
        "reply": "Your response here",
        "emotion": "HAPPY"
    }

    Choose exactly one emotion from:
    NEUTRAL, HAPPY, SAD, ANGRY, CURIOUS,
    SURPRISED, CONFUSED, EXCITED, EMPATHETIC.

    Select the emotion that best matches your response.
    Do not include markdown or anything outside the JSON.
    """

    try:
        result = client.chat.completions.create(
            model="openrouter/free",
            messages=[
                {"role": "system", "content": system_prompt},
                {"role": "user", "content": request.message}
            ]
        )

        content = result.choices[0].message.content

        if not content:
            raise ValueError("Empty AI response")

        raw = content.strip()

        if raw.startswith("```"):
            raw = raw.split("\n", 1)[1].rsplit("```", 1)[0]

        data = json.loads(raw)

        reply = data.get("reply")
        emotion = data.get("emotion", "NEUTRAL")

        if not isinstance(reply, str) or not reply.strip():
            raise ValueError("Invalid reply")

        if emotion not in EMOTIONS:
            emotion = "NEUTRAL"

        print(f"Reply ({emotion}): {reply}", flush=True)

        return {
            "reply": reply,
            "emotion": emotion
        }

    except Exception as error:
        print("AI Error:", error)
        raise HTTPException(
            status_code=502,
            detail="AI request failed. Check the server terminal."
        )
