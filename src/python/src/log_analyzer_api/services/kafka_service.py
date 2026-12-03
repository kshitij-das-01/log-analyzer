"""
Kafka Service Layer

Python service layer orchestrating C++ Kafka operations via pybind11 bindings.
Provides async/await wrapper for blocking C++ calls and integrates with FastAPI.
"""

import asyncio
import logging
from typing import Optional, List, Dict, Any

logger = logging.getLogger(__name__)


class KafkaProducerService:
    """Wrapper for C++ Kafka Producer via pybind11 bindings."""
    
    def __init__(self, brokers: str = "localhost:9092"):
        self.brokers = brokers
        self._producer = None
        self._initialized = False
    
    def _ensure_initialized(self):
        """Lazy initialization of C++ producer."""
        if not self._initialized:
            try:
                from log_analyzer_api.bindings import cpp_bindings
                self._producer = cpp_bindings.KafkaProducer(self.brokers)
                self._initialized = True
                logger.info(f"KafkaProducer initialized with brokers: {self.brokers}")
            except Exception as e:
                logger.error(f"Failed to initialize KafkaProducer: {e}")
                self._producer = None
    
    async def produce(self, topic: str, key: Optional[str] = None, value: Optional[str] = None) -> Dict[str, Any]:
        """Produce a message to Kafka topic.
        
        Args:
            topic: Kafka topic name
            key: Optional message key
            value: Message value (log entry JSON string)
        
        Returns:
            Dict with success status
        """
        self._ensure_initialized()
        
        if self._producer is None:
            return {"success": False, "error": "Kafka producer not initialized"}
        
        try:
            # Run blocking C++ call in executor to avoid event loop blocking
            loop = asyncio.get_running_loop()
            result = await loop.run_in_executor(
                None, 
                self._producer.produce, topic, key, value
            )
            return {"success": True, "topic": topic}
        except Exception as e:
            logger.error(f"Kafka produce error: {e}")
            return {"success": False, "error": str(e)}
    
    async def flush(self, timeout_ms: int = 5000) -> Dict[str, Any]:
        """Flush all pending messages.
        
        Args:
            timeout_ms: Maximum wait time in milliseconds
        
        Returns:
            Dict with success status
        """
        self._ensure_initialized()
        
        if self._producer is None:
            return {"success": False, "error": "Kafka producer not initialized"}
        
        try:
            loop = asyncio.get_running_loop()
            result = await loop.run_in_executor(None, self._producer.flush, timeout_ms)
            return {"success": True}
        except Exception as e:
            logger.error(f"Kafka flush error: {e}")
            return {"success": False, "error": str(e)}
    
    def is_connected(self) -> bool:
        """Check if producer is connected to Kafka brokers."""
        self._ensure_initialized()
        return self._producer is not None


class KafkaConsumerService:
    """Wrapper for C++ Kafka Consumer via pybind11 bindings."""
    
    def __init__(self, brokers: str = "localhost:9092", group_id: str = "log-analyzer"):
        self.brokers = brokers
        self.group_id = group_id
        self._consumer = None
        self._initialized = False
        self._subscribed_topics = []
    
    def _ensure_initialized(self):
        """Lazy initialization of C++ consumer."""
        if not self._initialized:
            try:
                from log_analyzer_api.bindings import cpp_bindings
                self._consumer = cpp_bindings.KafkaConsumer(self.brokers, self.group_id)
                self._initialized = True
                logger.info(f"KafkaConsumer initialized with brokers: {self.brokers}, group: {self.group_id}")
            except Exception as e:
                logger.error(f"Failed to initialize KafkaConsumer: {e}")
                self._consumer = None
    
    async def subscribe(self, topics: List[str]) -> Dict[str, Any]:
        """Subscribe to Kafka topics.
        
        Args:
            topics: List of topic names to subscribe to
        
        Returns:
            Dict with success status
        """
        self._ensure_initialized()
        
        if self._consumer is None:
            return {"success": False, "error": "Kafka consumer not initialized"}
        
        try:
            loop = asyncio.get_running_loop()
            result = await loop.run_in_executor(None, self._consumer.subscribe, topics)
            self._subscribed_topics = topics
            return {"success": True, "topics": topics}
        except Exception as e:
            logger.error(f"Kafka subscribe error: {e}")
            return {"success": False, "error": str(e)}
    
    async def consume(self, timeout_ms: int = 1000) -> Dict[str, Any]:
        """Consume a message from subscribed topic.
        
        Args:
            timeout_ms: Maximum wait time in milliseconds
        
        Returns:
            Dict with message data
        """
        self._ensure_initialized()
        
        if self._consumer is None:
            return {"success": False, "error": "Kafka consumer not initialized", "message": None}
        
        try:
            loop = asyncio.get_running_loop()
            result = await loop.run_in_executor(None, self._consumer.consume, timeout_ms)
            return {"success": True, "message": result}
        except Exception as e:
            logger.error(f"Kafka consume error: {e}")
            return {"success": False, "error": str(e), "message": None}
    
    async def commit(self) -> Dict[str, Any]:
        """Commit consumer offsets.
        
        Returns:
            Dict with success status
        """
        self._ensure_initialized()
        
        if self._consumer is None:
            return {"success": False, "error": "Kafka consumer not initialized"}
        
        try:
            loop = asyncio.get_running_loop()
            result = await loop.run_in_executor(None, self._consumer.commit)
            return {"success": True}
        except Exception as e:
            logger.error(f"Kafka commit error: {e}")
            return {"success": False, "error": str(e)}
    
    def is_connected(self) -> bool:
        """Check if consumer is connected to Kafka brokers."""
        self._ensure_initialized()
        return self._consumer is not None


class KafkaTopicService:
    """Wrapper for C++ Kafka Topic Manager via pybind11 bindings."""
    
    def __init__(self, brokers: str = "localhost:9092"):
        self.brokers = brokers
        self._manager = None
        self._initialized = False
    
    def _ensure_initialized(self):
        """Lazy initialization of C++ topic manager."""
        if not self._initialized:
            try:
                from log_analyzer_api.bindings import cpp_bindings
                self._manager = cpp_bindings.KafkaTopicManager(self.brokers)
                self._initialized = True
                logger.info(f"KafkaTopicManager initialized with brokers: {self.brokers}")
            except Exception as e:
                logger.error(f"Failed to initialize KafkaTopicManager: {e}")
                self._manager = None
    
    async def create_topic(self, topic: str, num_partitions: int = 1, replication_factor: int = 1) -> Dict[str, Any]:
        """Create a new Kafka topic.
        
        Args:
            topic: Topic name
            num_partitions: Number of partitions
            replication_factor: Replication factor
        
        Returns:
            Dict with success status
        """
        self._ensure_initialized()
        
        if self._manager is None:
            return {"success": False, "error": "KafkaTopicManager not initialized"}
        
        try:
            # Run blocking C++ call in executor
            loop = asyncio.get_running_loop()
            result = await loop.run_in_executor(None, self._manager.create_topic, topic, num_partitions, replication_factor)
            return {"success": True, "topic": topic}
        except Exception as e:
            logger.error(f"Kafka create_topic error: {e}")
            return {"success": False, "error": str(e)}
    
    async def list_topics(self, timeout_ms: int = 5000) -> Dict[str, Any]:
        """List all Kafka topics.
        
        Args:
            timeout_ms: Timeout in milliseconds
        
        Returns:
            Dict with topic list
        """
        self._ensure_initialized()
        
        if self._manager is None:
            return {"success": False, "error": "KafkaTopicManager not initialized", "topics": []}
        
        try:
            # Run blocking C++ call in executor
            loop = asyncio.get_running_loop()
            result = await loop.run_in_executor(None, self._manager.list_topics, timeout_ms)
            return {"success": True, "topics": result}
        except Exception as e:
            logger.error(f"Kafka list_topics error: {e}")
            return {"success": False, "error": str(e), "topics": []}
    
    async def delete_topic(self, topic: str) -> Dict[str, Any]:
        """Delete a Kafka topic.
        
        Args:
            topic: Topic name to delete
        
        Returns:
            Dict with success status
        """
        self._ensure_initialized()
        
        if self._manager is None:
            return {"success": False, "error": "KafkaTopicManager not initialized"}
        
        try:
            # Run blocking C++ call in executor
            loop = asyncio.get_running_loop()
            result = await loop.run_in_executor(None, self._manager.delete_topic, topic)
            return {"success": True, "topic": topic}
        except Exception as e:
            logger.error(f"Kafka delete_topic error: {e}")
            return {"success": False, "error": str(e)}
    
    async def describe_topic(self, topic: str) -> Dict[str, Any]:
        """Get topic metadata.
        
        Args:
            topic: Topic name
        
        Returns:
            Dict with topic metadata
        """
        self._ensure_initialized()
        
        if self._manager is None:
            return {"success": False, "error": "KafkaTopicManager not initialized", "metadata": {}}
        
        try:
            # Run blocking C++ call in executor
            loop = asyncio.get_running_loop()
            result = await loop.run_in_executor(None, self._manager.describe_topic, topic)
            return {"success": True, "metadata": result}
        except Exception as e:
            logger.error(f"Kafka describe_topic error: {e}")
            return {"success": False, "error": str(e), "metadata": {}}


class KafkaService:
    """Unified Kafka service accessor."""
    
    def __init__(self, brokers: str = "localhost:9092"):
        self.producer = KafkaProducerService(brokers)
        self.consumer = KafkaConsumerService(brokers)
        self.topics = KafkaTopicService(brokers)
    
    def get_status(self) -> Dict[str, Any]:
        """Get Kafka service status."""
        return {
            "producers_connected": self.producer.is_connected(),
            "consumers_connected": self.consumer.is_connected(),
            "topics_manager_initialized": self.topics._initialized,
            "brokers": self.brokers if hasattr(self, 'brokers') else "localhost:9092"
        }
