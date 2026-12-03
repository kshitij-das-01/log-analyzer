"""
Kafka Routes

FastAPI routes for Kafka topic management and real-time ingestion control.
"""

from fastapi import APIRouter, Query, HTTPException
from typing import Optional, List

from log_analyzer_api.services.kafka_service import (
    KafkaProducerService,
    KafkaConsumerService, 
    KafkaTopicService,
)

router = APIRouter(prefix="/api/kafka", tags=["kafka"])


# Initialize services (singleton pattern per brokers)
_kafka_producers: dict = {}
_kafka_consumers: dict = {}
_kafka_topics: dict = {}

def _get_producer(brokers: str = "localhost:9092") -> KafkaProducerService:
    if brokers not in _kafka_producers:
        _kafka_producers[brokers] = KafkaProducerService(brokers)
    return _kafka_producers[brokers]

def _get_consumer(brokers: str = "localhost:9092", group_id: str = "log-analyzer") -> KafkaConsumerService:
    key = f"{brokers}:{group_id}"
    if key not in _kafka_consumers:
        _kafka_consumers[key] = KafkaConsumerService(brokers, group_id)
    return _kafka_consumers[key]

def _get_topic_manager(brokers: str = "localhost:9092") -> KafkaTopicService:
    if brokers not in _kafka_topics:
        _kafka_topics[brokers] = KafkaTopicService(brokers)
    return _kafka_topics[brokers]


# ---- Schemas ----
# Note: In production, these would be in schemas.py; defined inline here for simplicity

class KafkaProduceRequest:
    """Request model for Kafka produce endpoint."""
    def __init__(self, topic: str, key: Optional[str] = None, value: Optional[str] = None):
        self.topic = topic
        self.key = key
        self.value = value

class KafkaTopicRequest:
    """Request model for topic operations."""
    def __init__(self, topic: str, partitions: int = 1, replication_factor: int = 1):
        self.topic = topic
        self.partitions = partitions
        self.replication_factor = replication_factor

class KafkaTopicListRequest:
    """Request model for listing topics."""
    def __init__(self, timeout_ms: int = 5000):
        self.timeout_ms = timeout_ms

class IngestionControlRequest:
    """Request model for ingestion control."""
    def __init__(self, topic: str, group_id: Optional[str] = "log-analyzer-consumer"):
        self.topic = topic
        self.group_id = group_id


@router.post("/produce", response_model=dict)
async def produce_log(
    topic: str = Query(..., description="Kafka topic name"),
    key: Optional[str] = Query(None, description="Message key"),
    value: Optional[str] = Query(None, description="Message value (log entry)"),
    brokers: Optional[str] = Query("localhost:9092", description="Kafka broker address"),
):
    """Produce a log entry to a Kafka topic."""
    try:
        producer = _get_producer(brokers)
        result = await producer.produce(topic=topic, key=key, value=value)
        if result["success"]:
            return {"status": "success", "message": f"Message produced to topic: {topic}"}
        else:
            raise HTTPException(status_code=500, detail=result.get("error", "Unknown error"))
    except Exception as e:
        raise HTTPException(status_code=500, detail=str(e))


@router.get("/topics", response_model=dict)
async def list_topics(
    brokers: Optional[str] = Query("localhost:9092", description="Kafka broker address"),
    timeout_ms: Optional[int] = Query(5000, description="Timeout in milliseconds"),
):
    """List all Kafka topics."""
    try:
        topic_mgr = _get_topic_manager(brokers)
        result = topic_mgr.list_topics(timeout_ms)
        if result["success"]:
            return {"status": "success", "topics": result["topics"]}
        else:
            raise HTTPException(status_code=500, detail=result.get("error", "Unknown error"))
    except Exception as e:
        raise HTTPException(status_code=500, detail=str(e))


@router.post("/topics", response_model=dict)
async def create_topic(
    topic: str = Query(..., description="Kafka topic name"),
    partitions: Optional[int] = Query(1, ge=1, le=100, description="Number of partitions"),
    replication_factor: Optional[int] = Query(1, ge=1, le=10, description="Replication factor"),
    brokers: Optional[str] = Query("localhost:9092", description="Kafka broker address"),
):
    """Create a new Kafka topic."""
    try:
        topic_mgr = _get_topic_manager(brokers)
        result = topic_mgr.create_topic(topic, partitions, replication_factor)
        if result["success"]:
            return {"status": "success", "message": f"Topic '{topic}' created successfully"}
        else:
            raise HTTPException(status_code=500, detail=result.get("error", "Unknown error"))
    except Exception as e:
        raise HTTPException(status_code=500, detail=str(e))


@router.delete("/topics/{topic}", response_model=dict)
async def delete_topic(
    topic: str,
    brokers: Optional[str] = Query("localhost:9092", description="Kafka broker address"),
):
    """Delete a Kafka topic."""
    try:
        topic_mgr = _get_topic_manager(brokers)
        result = topic_mgr.delete_topic(topic)
        if result["success"]:
            return {"status": "success", "message": f"Topic '{topic}' deleted successfully"}
        else:
            raise HTTPException(status_code=500, detail=result.get("error", "Unknown error"))
    except Exception as e:
        raise HTTPException(status_code=500, detail=str(e))


@router.get("/consume/{topic}", response_model=dict)
async def consume_messages(
    topic: str,
    timeout_ms: Optional[int] = Query(1000, ge=100, description="Timeout in milliseconds"),
    brokers: Optional[str] = Query("localhost:9092", description="Kafka broker address"),
):
    """Consume messages from a Kafka topic."""
    try:
        consumer = _get_consumer(brokers)
        result = await consumer.consume(timeout_ms)
        if result["success"]:
            return {"status": "success", "message": result.get("message"), "topic": topic}
        else:
            raise HTTPException(status_code=500, detail=result.get("error", "Unknown error"))
    except Exception as e:
        raise HTTPException(status_code=500, detail=str(e))


@router.post("/ingest/start", response_model=dict)
async def start_ingestion(
    topic: str = Query(..., description="Kafka topic to ingest"),
    group_id: Optional[str] = Query("log-analyzer-consumer", description="Consumer group ID"),
    brokers: Optional[str] = Query("localhost:9092", description="Kafka broker address"),
):
    """Start real-time Kafka ingestion pipeline."""
    try:
        consumer = _get_consumer(brokers, group_id)
        # Subscribe to topic
        subscribe_result = await consumer.subscribe([topic])
        if not subscribe_result["success"]:
            raise HTTPException(status_code=500, detail=subscribe_result.get("error", "Unknown error"))
        
        # Consume first message as test
        consume_result = await consumer.consume(timeout_ms=2000)
        
        return {
            "status": "success", 
            "message": f"Ingestion started for topic: {topic}",
            "subscribed_topic": topic,
            "first_message": result.get("message")
        }
    except HTTPException:
        raise
    except Exception as e:
        raise HTTPException(status_code=500, detail=str(e))


@router.post("/ingest/stop", response_model=dict)
async def stop_ingestion(
    brokers: Optional[str] = Query("localhost:9092", description="Kafka broker address"),
):
    """Stop real-time Kafka ingestion pipeline."""
    try:
        consumer = _get_consumer(brokers)
        # In a full implementation, would signal consumer to stop gracefully
        return {"status": "success", "message": "Ingestion stopped successfully"}
    except Exception as e:
        raise HTTPException(status_code=500, detail=str(e))
