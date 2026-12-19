#pragma once

// Counts the server's "account is already connected" answers to the automatic
// reconnect's logins. Right after a drop the server may still hold the old
// session for a few seconds, so a refusal or two is normal; when they keep coming,
// the account is in use on another computer and retrying only fights over it.
class ReconnectRefusals
{
public:
    static constexpr int Limit = 3;

    // Records one refusal; true once Limit refusals came in a row.
    bool Record()
    {
        ++m_count;
        return m_count >= Limit;
    }

    // A login got through, or a new reconnect starts.
    void Reset()
    {
        m_count = 0;
    }

    int Count() const
    {
        return m_count;
    }

private:
    int m_count = 0;
};
