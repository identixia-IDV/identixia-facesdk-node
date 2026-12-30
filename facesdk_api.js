"use strict";

async function call(base, token, route, body) {
  const response = await fetch(base.replace(/\/$/, "") + route, {
    method: "POST",
    headers: { Authorization: "Bearer " + token, "Content-Type": "application/json" },
    body: JSON.stringify(body),
  });
  return response.json();
}

function imageBody(operation, image, extra) {
  return {
    schema: "ix.face/1",
    operation,
    input: { image: { base64: Buffer.from(image).toString("base64") } },
    ...(extra || {}),
  };
}

module.exports = {
  call,
  detectFaces: (base, token, image) => call(base, token, "/api/face/v1/faces/detect", imageBody("detectFaces", image, { fields: ["faces.boundingBox"] })),
  verifyFace: (base, token, selfie, portrait) => call(base, token, "/api/face/v1/faces/verify", {
    schema: "ix.face/1",
    operation: "verifyFace",
    input: {
      probe: { subject: { image: { base64: Buffer.from(selfie).toString("base64") } } },
      reference: { subject: { image: { base64: Buffer.from(portrait).toString("base64") } } },
    },
    fields: ["decision"],
  }),
};
