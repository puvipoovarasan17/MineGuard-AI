"""
MineGuard AI - Explainable Multi-Sensor Hazard Classification Engine
Evaluates sensor telemetry matrices to predict mine safety risks with contributing factor attribution.
"""

from dataclasses import dataclass
from typing import Dict, List, Tuple

@dataclass
class MineTelemetry:
    node_id: str
    ch4_ppm: float
    co_ppm: float
    temperature_c: float
    humidity_pct: float
    flame_detected: bool
    smoke_detected: bool

class MineHazardClassifier:
    def __init__(self):
        # MSHA & Standard Empirical Mining Safety Thresholds (Prototype Scale)
        self.CH4_CRITICAL_PPM = 250.0
        self.CH4_WARNING_PPM  = 125.0
        self.CO_CRITICAL_PPM  = 50.0
        self.CO_WARNING_PPM   = 25.0
        self.TEMP_CRITICAL_C  = 45.0
        self.TEMP_WARNING_C   = 38.0

    def evaluate_risk(self, telemetry: MineTelemetry) -> Tuple[str, float, List[str]]:
        """
        Returns:
            - Risk Level: 'SAFE', 'WARNING', 'CRITICAL'
            - Hazard Index: 0.0 to 1.0
            - Contributing Factors: List of explanatory indicators
        """
        reasons = []
        severity_score = 0.0

        # Methane (CH4) Check
        if telemetry.ch4_ppm >= self.CH4_CRITICAL_PPM:
            severity_score += 0.45
            reasons.append(f"Methane level critical ({telemetry.ch4_ppm:.1f} ppm >= {self.CH4_CRITICAL_PPM} ppm)")
        elif telemetry.ch4_ppm >= self.CH4_WARNING_PPM:
            severity_score += 0.20
            reasons.append(f"Methane elevation detected ({telemetry.ch4_ppm:.1f} ppm)")

        # Carbon Monoxide (CO) Check
        if telemetry.co_ppm >= self.CO_CRITICAL_PPM:
            severity_score += 0.40
            reasons.append(f"Toxic Carbon Monoxide threshold breached ({telemetry.co_ppm:.1f} ppm)")
        elif telemetry.co_ppm >= self.CO_WARNING_PPM:
            severity_score += 0.15
            reasons.append(f"Carbon Monoxide accumulation ({telemetry.co_ppm:.1f} ppm)")

        # Fire / Flame Check
        if telemetry.flame_detected:
            severity_score += 0.50
            reasons.append("Active open flame / thermal ignition signature detected")

        # Smoke Check
        if telemetry.smoke_detected:
            severity_score += 0.25
            reasons.append("Atmospheric smoke particulates detected")

        # Thermal Excursion Check
        if telemetry.temperature_c >= self.TEMP_CRITICAL_C:
            severity_score += 0.20
            reasons.append(f"Severe ambient temperature ({telemetry.temperature_c:.1f} C)")

        severity_score = min(1.0, severity_score)

        if severity_score >= 0.45 or telemetry.flame_detected or telemetry.ch4_ppm >= self.CH4_CRITICAL_PPM:
            risk_level = "CRITICAL"
        elif severity_score >= 0.20:
            risk_level = "WARNING"
        else:
            risk_level = "SAFE"
            reasons.append("All monitored atmospheric and thermal variables within baseline parameters.")

        return risk_level, round(severity_score * 100, 1), reasons

if __name__ == "__main__":
    classifier = MineHazardClassifier()

    sample_event = MineTelemetry(
        node_id="NODE03",
        ch4_ppm=280.4,
        co_ppm=18.2,
        temperature_c=46.2,
        humidity_pct=81.0,
        flame_detected=False,
        smoke_detected=True
    )

    risk, score, rationale = classifier.evaluate_risk(sample_event)
    print(f"=== MINEGUARD AI HAZARD ASSESSMENT [{sample_event.node_id}] ===")
    print(f"Status   : {risk} (Severity Index: {score}%)")
    print("Rationale:")
    for r in rationale:
        print(f"  - {r}")
