# UMGCapture.py - Screenshot and Capture Functionality

"""
UMG Capture Module

Provides screenshot and rendering capture capabilities for UMG widgets.
Part of the UE-SynthUI data generation pipeline.

Note: Requires C++ implementation of screenshot commands in the MCP server.
See models/docs/SCREENSHOT_IMPLEMENTATION_SPEC.md for implementation details.
"""

import json
from typing import Dict, Any, Optional
from pathlib import Path


class UMGCapture:
    """
    Client for capturing screenshots and renders of UMG widgets.
    
    This class provides methods to:
    - Capture viewport screenshots
    - Capture UMG widget screenshots
    - Save renders to various image formats
    """
    
    def __init__(self, client):
        """
        Initialize the UMGCapture client.
        
        Args:
            client: UnrealConnection instance from UmgMcpServer
        """
        self.client = client
    
    def take_screenshot(
        self,
        output_path: str,
        width: int = 1920,
        height: int = 1080,
        format: str = "PNG"
    ) -> Dict[str, Any]:
        """
        Take a screenshot of the current active viewport.
        
        This captures whatever is currently visible in the Unreal Editor viewport,
        including the UMG preview window if it's active.
        
        Args:
            output_path: Full path where screenshot should be saved
                        Example: "C:/Screenshots/test_001.png"
            width: Screenshot width in pixels (default: 1920)
            height: Screenshot height in pixels (default: 1080)
            format: Image format - "PNG", "JPG", "BMP" (default: "PNG")
            
        Returns:
            Dict with structure:
            {
                "status": "success" or "error",
                "result": {
                    "data": {
                        "path": "C:/Screenshots/test_001.png",
                        "width": 1920,
                        "height": 1080,
                        "format": "PNG"
                    }
                },
                "error": "error message if failed"
            }
            
        Example:
            >>> capture = UMGCapture(connection)
            >>> result = capture.take_screenshot("C:/temp/screenshot.png")
            >>> print(result['result']['data']['path'])
            C:/temp/screenshot.png
        """
        # Validate parameters
        if not output_path:
            return {
                "status": "error",
                "error": "output_path is required"
            }
        
        # Ensure output directory exists
        output_dir = Path(output_path).parent
        output_dir.mkdir(parents=True, exist_ok=True)
        
        # Normalize path for Unreal (forward slashes)
        normalized_path = output_path.replace("\\", "/")
        
        params = {
            "output_path": normalized_path,
            "width": width,
            "height": height,
            "format": format.upper()
        }
        
        return self.client.send_command("take_screenshot", params)
    
    def take_umg_screenshot(
        self,
        asset_path: str,
        output_path: str,
        width: int = 1920,
        height: int = 1080
    ) -> Dict[str, Any]:
        """
        Take a screenshot of a specific UMG widget asset.
        
        This opens the UMG asset, renders the canvas, and saves a clean screenshot
        without editor UI elements.
        
        Args:
            asset_path: Path to UMG asset
                       Example: "/Game/UI/MainMenu_WBP"
            output_path: Where to save screenshot
                        Example: "C:/Screenshots/mainmenu.png"
            width: Canvas width for rendering (default: 1920)
            height: Canvas height for rendering (default: 1080)
            
        Returns:
            Dict with status and file information
            
        Example:
            >>> capture = UMGCapture(connection)
            >>> result = capture.take_umg_screenshot(
            ...     "/Game/UI/MainMenu_WBP",
            ...     "C:/temp/mainmenu.png"
            ... )
            
        Note:
            This requires full C++ implementation. Currently returns a stub response.
            For now, use take_screenshot() with the UMG preview window open.
        """
        # Validate parameters
        if not asset_path:
            return {
                "status": "error",
                "error": "asset_path is required"
            }
        
        if not output_path:
            return {
                "status": "error",
                "error": "output_path is required"
            }
        
        # Ensure output directory exists
        output_dir = Path(output_path).parent
        output_dir.mkdir(parents=True, exist_ok=True)
        
        # Normalize paths
        normalized_output = output_path.replace("\\", "/")
        
        params = {
            "asset_path": asset_path,
            "output_path": normalized_output,
            "width": width,
            "height": height
        }
        
        return self.client.send_command("take_umg_screenshot", params)
    
    def batch_screenshot(
        self,
        asset_paths: list,
        output_dir: str,
        width: int = 1920,
        height: int = 1080,
        naming_pattern: str = "{asset_name}_{index:04d}.png"
    ) -> Dict[str, Any]:
        """
        Take screenshots of multiple UMG assets in batch.
        
        Args:
            asset_paths: List of UMG asset paths to screenshot
            output_dir: Directory where screenshots will be saved
            width: Screenshot width
            height: Screenshot height
            naming_pattern: Filename pattern with placeholders:
                          - {asset_name}: Name of the UMG asset
                          - {index}: Sequential index (with formatting)
                          - {timestamp}: Current timestamp
                          
        Returns:
            Dict with batch results:
            {
                "status": "success",
                "result": {
                    "data": {
                        "total": 10,
                        "successful": 8,
                        "failed": 2,
                        "screenshots": [
                            {"asset": "/Game/UI/Menu", "path": "...", "status": "success"},
                            ...
                        ]
                    }
                }
            }
            
        Example:
            >>> assets = ["/Game/UI/Menu", "/Game/UI/Dialog", "/Game/UI/HUD"]
            >>> result = capture.batch_screenshot(
            ...     assets,
            ...     "C:/Screenshots",
            ...     naming_pattern="{asset_name}.png"
            ... )
        """
        import time
        from datetime import datetime
        
        # Ensure output directory exists
        output_path = Path(output_dir)
        output_path.mkdir(parents=True, exist_ok=True)
        
        results = []
        successful = 0
        failed = 0
        
        for index, asset_path in enumerate(asset_paths):
            # Extract asset name from path
            asset_name = asset_path.split("/")[-1].replace("_WBP", "")
            
            # Generate filename
            timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")
            filename = naming_pattern.format(
                asset_name=asset_name,
                index=index,
                timestamp=timestamp
            )
            
            full_path = str(output_path / filename)
            
            # Take screenshot (using viewport method for now)
            # In future, use take_umg_screenshot when available
            result = self.take_screenshot(full_path, width, height)
            
            if result.get("status") == "success":
                successful += 1
                status = "success"
            else:
                failed += 1
                status = "error"
            
            results.append({
                "asset": asset_path,
                "path": full_path,
                "status": status,
                "error": result.get("error")
            })
            
            # Small delay to avoid overwhelming the editor
            time.sleep(0.1)
        
        return {
            "status": "success",
            "result": {
                "data": {
                    "total": len(asset_paths),
                    "successful": successful,
                    "failed": failed,
                    "screenshots": results
                }
            }
        }
    
    def capture_with_metadata(
        self,
        asset_path: str,
        output_dir: str,
        width: int = 1920,
        height: int = 1080,
        include_json: bool = True
    ) -> Dict[str, Any]:
        """
        Capture screenshot and save associated metadata for data generation pipeline.
        
        This is a convenience method that:
        1. Takes a screenshot
        2. Gets widget tree and layout data
        3. Saves both image and JSON metadata together
        
        Args:
            asset_path: UMG asset to capture
            output_dir: Output directory for paired data
            width: Screenshot dimensions
            height: Screenshot dimensions
            include_json: Whether to save JSON metadata (default: True)
            
        Returns:
            Dict with paths to saved image and JSON files
            
        Example:
            >>> result = capture.capture_with_metadata(
            ...     "/Game/UI/Menu_WBP",
            ...     "C:/Dataset/synthetic",
            ...     width=1920,
            ...     height=1080
            ... )
            >>> print(result['result']['data']['image_path'])
            C:/Dataset/synthetic/Menu_WBP_001.png
            >>> print(result['result']['data']['json_path'])
            C:/Dataset/synthetic/Menu_WBP_001.json
        """
        # This method would integrate with UMGGet to retrieve widget tree/layout
        # For now, return a placeholder
        return {
            "status": "error",
            "error": "capture_with_metadata not yet implemented - requires integration with UMGGet"
        }


# Convenience function for standalone usage
def create_capture_client(connection):
    """
    Create a UMGCapture client instance.
    
    Args:
        connection: UnrealConnection from UmgMcpServer
        
    Returns:
        UMGCapture instance
        
    Example:
        >>> from UmgMcpServer import UnrealConnection
        >>> from UMGCapture import create_capture_client
        >>> 
        >>> conn = UnrealConnection()
        >>> conn.connect()
        >>> capture = create_capture_client(conn)
        >>> capture.take_screenshot("C:/test.png")
    """
    return UMGCapture(connection)
