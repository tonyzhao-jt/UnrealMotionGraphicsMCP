"""
UMGDesignAnalyzer - Prepares design mockups for Copilot's native vision analysis.

ARCHITECTURE PRINCIPLE:
- Users are already in Copilot Chat (GPT-4o with vision support)
- We DO NOT call external APIs (Claude, OpenAI, etc.)
- Instead, we return metadata that signals the VS Code extension to:
  1. Pass the image reference directly to Copilot
  2. Include a specialized analysis prompt
  3. Let Copilot's native vision model do the analysis

This avoids:
- Double API costs
- Multiple API key configuration
- Unnecessary complexity
"""

import base64
import json
import logging
from typing import Dict, Any, Optional

logger = logging.getLogger("UMGDesignAnalyzer")


class UMGDesignAnalyzer:
    """
    Prepares design images for Copilot's vision analysis.
    
    This class returns metadata that instructs the VS Code extension
    to leverage Copilot's native GPT-4o vision capabilities.
    """

    def __init__(self):
        """Initialize the design analyzer."""
        self.analysis_prompt = self._create_analysis_prompt()
    
    def _create_analysis_prompt(self) -> str:
        """
        Creates the specialized prompt for Copilot's vision analysis.
        
        This prompt will be injected into the chat context when the image
        is processed by Copilot's vision model.
        """
        return """You are analyzing a UI design mockup to create Unreal Engine UMG widgets.

Analyze this design image and identify:

1. **Layout Structure**:
   - Root container type (Canvas, VerticalBox, HorizontalBox, Overlay, Grid, etc.)
   - Nested container hierarchy
   - Layout strategy (absolute positioning vs flexible layout)

2. **UI Components** (list each visible element):
   - Widget type: Button, TextBlock, Image, EditableText, ProgressBar, Slider, CheckBox, etc.
   - Position: X, Y coordinates (if using Canvas)
   - Size: Width, Height
   - Alignment: How it's anchored or aligned
   - Text content: Any visible text
   - Visual style: Colors, fonts, borders, backgrounds
   - State: Normal, hovered, pressed, disabled appearances

3. **Visual Hierarchy**:
   - Parent-child relationships
   - Z-order (layering)
   - Groups or sections

4. **Implementation Steps**:
   Provide a step-by-step plan to create this UI using UMG widgets:
   - Order of widget creation
   - Property values for each widget
   - Suggested names for widgets
   - Any animations or interactions visible

Format your response clearly with widget details that can be directly used to create UMG widgets."""
    
    def analyze_design_image(
        self,
        image_base64: str,
        image_type: str = "png",
        context: Optional[str] = None
    ) -> Dict[str, Any]:
        """
        Prepares design image metadata for Copilot's native vision analysis.
        
        Args:
            image_base64: Base64 encoded image data
            image_type: Image format (png, jpg, jpeg, gif, webp)
            context: Optional user-provided context about the design
            
        Returns:
            Dictionary with status and instructions for the VS Code extension
        """
        try:
            # Validate image data
            if not image_base64:
                logger.error("No image data provided")
                return {
                    "status": "error",
                    "error": "No image data provided"
                }
            
            # Calculate image size for logging
            image_size_kb = len(image_base64) / 1024
            logger.info(f"Image prepared for Copilot analysis: {image_size_kb:.2f} KB ({image_type})")
            
            # Return metadata that signals: "Use Copilot's native vision"
            return {
                "status": "use_copilot_vision",
                "data": {
                    "mode": "copilot_native_vision",
                    "image_info": {
                        "size_kb": round(image_size_kb, 2),
                        "format": image_type,
                        "base64_length": len(image_base64)
                    },
                    "analysis_prompt": self.analysis_prompt,
                    "user_context": context,
                    "instructions": {
                        "for_extension": (
                            "Do NOT call external APIs. "
                            "Pass the image reference to Copilot's language model "
                            "with the provided analysis_prompt. "
                            "Copilot's GPT-4o has native vision support."
                        ),
                        "for_copilot": (
                            "Analyze the user's uploaded design image using your vision capabilities. "
                            "Follow the analysis_prompt structure to identify UMG widgets."
                        )
                    }
                }
            }
            
        except Exception as e:
            logger.error(f"Error preparing image for analysis: {e}", exc_info=True)
            return {
                "status": "error",
                "error": f"Failed to prepare image: {str(e)}"
            }
    
    def get_analysis_prompt(self) -> str:
        """
        Returns the analysis prompt for external use.
        
        Returns:
            The prompt string used for vision analysis
        """
        return self.analysis_prompt
