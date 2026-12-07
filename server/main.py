
import os
import json
from fastapi import FastAPI, HTTPException
from pydantic import BaseModel
from openai import OpenAI
from dotenv import load_dotenv

load_dotenv()

app = FastAPI(title="Cyber Buddy Backend")

EMOTIONS = [
    "NEUTRAL", "HAPPY", "SAD", "ANGRY",
    "CURIOUS", "SURPRISED", "CONFUSED",
    "EXCITED", "EMPATHETIC"
]

class ChatRequest(BaseModel):
    message: str

def get_ai_client():
    key = os.getenv("OPENROUTER_API_KEY")

    if not key:
        raise HTTPException(
            status_code=503,
            detail="OpenRouter API key is missing"
        )

    return OpenAI(
        api_key=key,
        base_url="https://openrouter.ai/api/v1"
    )

@app.get("/")
def home():
    return {"message": "Cyber Buddy Backend is running!"}

@app.get("/health")
def health():
    return {"status": "online"}

@app.post("/chat")
def chat(request: ChatRequest):

    client = get_ai_client()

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
