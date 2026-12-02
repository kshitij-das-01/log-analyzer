"""
Kafka Integration Tests

Tests for Kafka integration phase (D10).
These tests verify the Python service layer and FastAPI routes structure.
Integration tests with actual Kafka broker are skipped; unit tests verify
imports, class structure, and route registration.
"""

import sys
import pytest
from fastapi.testclient import TestClient
from log_analyzer_api.main import app

client = TestClient(app)


def test_kafka_service_imports():
    """Test that Kafka service classes can be imported."""
    from log_analyzer_api.services.kafka_service import (
        KafkaProducerService,
        KafkaConsumerService,
        KafkaTopicService,
    )
    # Verify classes are defined
    assert KafkaProducerService is not None
    assert KafkaConsumerService is not None
    assert KafkaTopicService is not None


def test_kafka_service_instantiation():
    """Test Kafka service class instantiation."""
    from log_analyzer_api.services.kafka_service import KafkaProducerService
    ps = KafkaProducerService("localhost:9092")
    assert ps is not None
    assert ps.brokers == "localhost:9092"


def test_kafka_producer_service_methods():
    """Test KafkaProducerService has required methods."""
    from log_analyzer_api.services.kafka_service import KafkaProducerService
    ps = KafkaProducerService("localhost:9092")
    assert hasattr(ps, "produce")
    assert hasattr(ps, "flush")
    assert hasattr(ps, "is_connected")


def test_kafka_consumer_service_methods():
    """Test KafkaConsumerService has required methods."""
    from log_analyzer_api.services.kafka_service import KafkaConsumerService
    cs = KafkaConsumerService("localhost:9092", "test-group")
    assert hasattr(cs, "subscribe")
    assert hasattr(cs, "consume")
    assert hasattr(cs, "commit")
    assert hasattr(cs, "is_connected")


def test_kafka_topic_service_methods():
    """Test KafkaTopicService has required methods."""
    from log_analyzer_api.services.kafka_service import KafkaTopicService
    ts = KafkaTopicService("localhost:9092")
    assert hasattr(ts, "create_topic")
    assert hasattr(ts, "list_topics")
    assert hasattr(ts, "delete_topic")


def test_kafka_routes_registered():
    """Test that Kafka routes are registered in the FastAPI app."""
    from log_analyzer_api.api.routes.kafka import router
    from fastapi import FastAPI
    
    test_app = FastAPI()
    test_app.include_router(router)
    
    # Check that route paths exist
    route_paths = [route.path for route in router.routes if hasattr(route, 'path')]
    expected_paths = [
        "/api/kafka/produce",
        "/api/kafka/topics",
        "/api/kafka/consume/{topic}",
        "/api/kafka/ingest/start",
        "/api/kafka/ingest/stop",
    ]
    
    for expected in expected_paths:
        # Check with or without trailing slash
        found = any(route_path == expected or route_path == expected + "/" 
                    for route_path in route_paths)
        assert found, f"Expected route {expected} not found in {route_paths}"


def test_app_kafka_routes():
    """Test Kafka routes are registered in the main app."""
    response = client.get("/api/kafka/topics")
    # May return 503 if Kafka broker unavailable, but should not be 404
    assert response.status_code in [200, 503], f"Expected 200 or 503, got {response.status_code}"


if __name__ == "__main__":
    pytest.main([__file__, "-v"])
