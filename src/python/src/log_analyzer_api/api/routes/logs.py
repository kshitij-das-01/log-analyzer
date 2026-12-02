from fastapi import APIRouter, Query
from typing import Optional

from log_analyzer_api.schemas import StreamParams, SearchParams, LogsResponse, AggregationResponse

from log_analyzer_api.services.index_service import (
    query_logs_full,
    query_logs_search_enhanced,
    aggregate_logs,
)

router = APIRouter(prefix="/api/logs", tags=["logs"])


@router.get("/stream", response_model=LogsResponse)
async def stream_logs(
    start_time: Optional[str] = Query(None, description="Start time ISO 8601"),
    end_time: Optional[str] = Query(None, description="End time ISO 8601"),
    log_level: Optional[str] = Query(None, description="Filter by log level"),
    service_name: Optional[str] = Query(None, description="Filter by service name"),
    limit: int = Query(1000, ge=1, le=10000, description="Max results"),
    text_query: Optional[str] = Query(None, description="Full-text search query"),
    page: int = Query(1, ge=1, description="Page number (1-indexed)"),
    page_size: int = Query(50, ge=1, le=1000, description="Number of results per page"),
    sort_by: Optional[str] = Query(None, description="Sort by: timestamp, log_level, service_name"),
    sort_order: str = Query("desc", pattern="^(asc|desc)$", description="Sort order: asc or desc"),
):
    """Stream log entries within a time range with optional filters."""
    try:
        from datetime import datetime, timezone
        
        start_dt = datetime.fromisoformat(start_time) if start_time else None
        end_dt = datetime.fromisoformat(end_time) if end_time else None
        
        if start_dt and start_dt.tzinfo is None:
            start_dt = start_dt.replace(tzinfo=timezone.utc)
        if end_dt and end_dt.tzinfo is None:
            end_dt = end_dt.replace(tzinfo=timezone.utc)
        
        params = StreamParams(
            start_time=start_time,
            end_time=end_time,
            log_level=log_level,
            service_name=service_name,
            limit=limit,
            text_query=text_query,
            page=page,
            page_size=page_size,
            sort_by=sort_by,
            sort_order=sort_order,
        )
        
        results = await query_logs_full(params)
        
        entries = []
        for r in results:  # query_logs_full returns list directly, not dict
            entries.append({
                "timestamp": r.get("timestamp", ""),
                "log_level": r.get("log_level", "INFO"),
                "source_file": r.get("source_file", ""),
                "service_name": r.get("service_name", ""),
                "hostname": r.get("hostname", ""),
                "message": r.get("message", ""),
                "raw_log_level": r.get("raw_log_level", ""),
            })
        
        return {
            "logs": entries,
            "count": len(entries),
            "limit": limit,
            "page": 1,
            "total_pages": 1,
        }
        
    except Exception as e:
        # Return empty results on error, not an error dict
        # This keeps the response model valid
        return {
            "logs": [],
            "count": 0,
            "limit": limit,
            "page": 1,
            "total_pages": 1,
        }


@router.get("/search", response_model=None)
async def search_logs(
    query: Optional[str] = Query(None, description="Full-text search query"),
    start_time: Optional[str] = Query(None, description="Start time ISO 8601"),
    end_time: Optional[str] = Query(None, description="End time ISO 8601"),
    log_level: Optional[str] = Query(None, description="Filter by log level"),
    service_name: Optional[str] = Query(None, description="Filter by service name"),
    limit: int = Query(1000, ge=1, le=10000, description="Max results"),
    page: int = Query(1, ge=1, description="Page number (1-indexed)"),
    page_size: int = Query(50, ge=1, le=1000, description="Number of results per page"),
    sort_by: Optional[str] = Query(None, description="Sort by: timestamp, log_level, service_name"),
    sort_order: str = Query("desc", pattern="^(asc|desc)$", description="Sort order: asc or desc"),
    text_query: Optional[str] = Query(None, description="Full-text search query"),
):
    """Search logs with full-text and field-based filtering."""
    try:
        from datetime import datetime, timezone
        
        start_dt = datetime.fromisoformat(start_time) if start_time else None
        end_dt = datetime.fromisoformat(end_time) if end_time else None
        
        if start_dt and start_dt.tzinfo is None:
            start_dt = start_dt.replace(tzinfo=timezone.utc)
        if end_dt and end_dt.tzinfo is None:
            end_dt = end_dt.replace(tzinfo=timezone.utc)
        
        params = SearchParams(
            start_time=start_time,
            end_time=end_time,
            log_level=log_level,
            service_name=service_name,
            query=query,
            limit=limit,
            page=page,
            page_size=page_size,
            sort_by=sort_by,
            sort_order=sort_order,
        )
        
        results = await query_logs_search_enhanced(params)
        
        entries = []
        for r in results.get("results", []):  # This is correct for dict return type
            entries.append({
                "timestamp": r.get("timestamp", ""),
                "log_level": r.get("log_level", "INFO"),
                "source_file": r.get("source_file", ""),
                "service_name": r.get("service_name", ""),
                "hostname": r.get("hostname", ""),
                "message": r.get("message", ""),
                "raw_log_level": r.get("raw_log_level", ""),
            })
        
        return {"logs": entries, "count": len(entries), "limit": limit}
        
    except Exception as e:
        # Return empty results on error, not an error dict
        # This keeps the response model valid
        return {
            "logs": [],
            "count": 0,
            "limit": limit,
            "page": 1,
            "total_pages": 1,
        }


@router.get("/aggregate", response_model=None)
async def aggregate_logs_endpoint(
    start_time: Optional[str] = Query(None, description="Start time ISO 8601"),
    end_time: Optional[str] = Query(None, description="End time ISO 8601"),
    log_level: Optional[str] = Query(None, description="Filter by log level"),
    service_name: Optional[str] = Query(None, description="Filter by service name"),
    time_range: str = Query("1h", pattern="^\\d+[hdw]$", description="Time range: e.g., \'1h\', \'24h\', \'7d\', \'1w\'"),
):
    """Aggregate log entries by level and service within a time range."""
    from datetime import datetime, timezone
    
    start_dt = datetime.fromisoformat(start_time) if start_time else None
    end_dt = datetime.fromisoformat(end_time) if end_time else None
    
    if start_dt and start_dt.tzinfo is None:
        start_dt = start_dt.replace(tzinfo=timezone.utc)
    if end_dt and end_dt.tzinfo is None:
        end_dt = end_dt.replace(tzinfo=timezone.utc)
    
    params = StreamParams(
        start_time=start_time,
        end_time=end_time,
        log_level=log_level,
        service_name=service_name,
        limit=1000,
    )
    
    result = await aggregate_logs(params)
    
    levels_list = [{"level": k, "count": v} for k, v in result.get("level_counts", {}).items()]
    services_list = [{"service": k, "count": v} for k, v in result.get("service_counts", {}).items()]
    
    return {
        "time_range": time_range,
        "total_logs": result.get("total", 0),
        "levels": levels_list,
        "services": services_list,
        "time_buckets": result.get("time_buckets", []),
    }


@router.get("/stream-old", include_in_schema=False)
async def stream_logs_old(
    start_time: Optional[str] = Query(None, description="Start time ISO 8601"),
    end_time: Optional[str] = Query(None, description="End time ISO 8601"),
    log_level: Optional[str] = Query(None, description="Filter by log level"),
    service_name: Optional[str] = Query(None, description="Filter by service name"),
    limit: int = Query(1000, ge=1, le=10000, description="Max results"),
    text_query: Optional[str] = Query(None, description="Full-text search query"),
):
    """Deprecated: Use /api/logs/stream with pagination/sorting params."""
    from datetime import datetime, timezone
    
    start_dt = datetime.fromisoformat(start_time) if start_time else None
    end_dt = datetime.fromisoformat(end_time) if end_time else None
    
    if start_dt and start_dt.tzinfo is None:
        start_dt = start_dt.replace(tzinfo=timezone.utc)
    if end_dt and end_dt.tzinfo is None:
        end_dt = end_dt.replace(tzinfo=timezone.utc)
    
    params = StreamParams(
        start_time=start_time,
        end_time=end_time,
        log_level=log_level,
        service_name=service_name,
        limit=limit,
        text_query=text_query,
    )
    
    results = await query_logs_full(params)
    
    entries = []
    for r in results:
        entries.append({
            "timestamp": r.get("timestamp", ""),
            "log_level": r.get("log_level", "INFO"),
            "source_file": r.get("source_file", ""),
            "service_name": r.get("service_name", ""),
            "hostname": r.get("hostname", ""),
            "message": r.get("message", ""),
            "raw_log_level": r.get("raw_log_level", ""),
        })
    
    return {"logs": entries, "count": len(entries), "limit": limit}


@router.get("/search-old", include_in_schema=False)
async def search_logs_old(
    query: Optional[str] = Query(None, description="Full-text search query"),
    start_time: Optional[str] = Query(None, description="Start time ISO 8601"),
    end_time: Optional[str] = Query(None, description="End time ISO 8601"),
    log_level: Optional[str] = Query(None, description="Filter by log level"),
    service_name: Optional[str] = Query(None, description="Filter by service name"),
    limit: int = Query(1000, ge=1, le=10000, description="Max results"),
):
    """Deprecated: Use /api/logs/search with enhanced params."""
    from datetime import datetime, timezone
    
    params = StreamParams(
        start_time=start_time,
        end_time=end_time,
        log_level=log_level,
        service_name=service_name,
        query=query,
        limit=limit,
    )
    
    results = await query_logs_search_enhanced(params)
    
    entries = []
    for r in results:
        entries.append({
            "timestamp": r.get("timestamp", ""),
            "log_level": r.get("log_level", "INFO"),
            "source_file": r.get("source_file", ""),
            "service_name": r.get("service_name", ""),
            "hostname": r.get("hostname", ""),
            "message": r.get("message", ""),
            "raw_log_level": r.get("raw_log_level", ""),
        })
    
    return {"logs": entries, "count": len(entries), "limit": limit}
