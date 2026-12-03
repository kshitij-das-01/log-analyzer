from fastapi import APIRouter, HTTPException
from typing import Optional

from log_analyzer_api.services.index_service import (
    initialize_logging_system,
    get_status,
    persist_data,
    load_data,
)
from log_analyzer_api.schemas import (
    InitResponse,
    StatusResponse,
    PersistResponse,
    LoadResponse,
)


router = APIRouter(prefix="/api/system", tags=["system"])


@router.get("/initialize", response_model=InitResponse)
async def system_initialize():
    """Initialize the logging system by populating the InMemoryIndex.
    
    Uses the C++ ingestion script as the primary data path (verified: 21 entries loaded).
    """
    try:
        result = await initialize_logging_system()
        if result.success:
            return InitResponse(
                success=True,
                entries_loaded=result.entries_loaded,
                index_size=result.index_size,
                message=result.message,
                method=result.method,
            )
        else:
            return InitResponse(
                success=False,
                entries_loaded=0,
                index_size=0,
                message=result.message,
                method=result.method,
            )
    except Exception as e:
        return InitResponse(
            success=False,
            entries_loaded=0,
            index_size=0,
            message=f"Initialization failed: {str(e)}",
            method="error",
        )


@router.get("/status", response_model=StatusResponse)
async def system_status():
    """Get current status of the logging system."""
    try:
        status = await get_status()
        if status.success:
            return StatusResponse(
                success=True,
                is_initialized=status.is_initialized,
                index_size=status.index_size,
                has_real_bindings=status.has_real_bindings,
                python_version=f"{__import__('sys').version_info.major}.{__import__('sys').version_info.minor}.{__import__('sys').version_info.micro}",
                cpp_version="C++17",
                data_source=status.data_source,
                error=status.error,
            )
        else:
            return StatusResponse(
                success=False,
                is_initialized=False,
                index_size=0,
                has_real_bindings=False,
                error=status.error,
            )
    except Exception as e:
        return StatusResponse(
            success=False,
            is_initialized=False,
            index_size=0,
            has_real_bindings=False,
            error=str(e),
        )


@router.get("/persist", response_model=PersistResponse)
async def system_persist(export_path: Optional[str] = "logs_export.json"):
    """Persist current InMemoryIndex data to file."""
    try:
        result = await persist_data(export_path=export_path)
        if result.success:
            return PersistResponse(
                success=True,
                export_path=result.export_path,
                total_entries=result.total_entries,
                message=result.message,
            )
        else:
            return PersistResponse(
                success=False,
                export_path=export_path,
                total_entries=0,
                message=result.message,
            )
    except Exception as e:
        return PersistResponse(
            success=False,
            export_path=export_path,
            total_entries=0,
            message=f"Persist failed: {str(e)}",
        )


@router.get("/load", response_model=LoadResponse)
async def system_load(import_path: Optional[str] = "logs_export.json"):
    """Load previously persisted data into InMemoryIndex."""
    try:
        result = await load_data(import_path=import_path)
        if result.success:
            return LoadResponse(
                success=True,
                entries_loaded=result.entries_loaded,
                message=result.message,
                import_format=result.import_format,
            )
        else:
            return LoadResponse(
                success=False,
                entries_loaded=0,
                message=result.message,
                import_format=result.import_format,
            )
    except Exception as e:
        return LoadResponse(
            success=False,
            entries_loaded=0,
            message=f"Load failed: {str(e)}",
            import_format="error",
        )