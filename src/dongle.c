/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongle.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: olpachec <olpachec@student.42vienna.com>   +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/16 12:45:42 by olpachec          #+#    #+#             */
/*   Updated: 2026/11/23 16:27:53 by olpachec         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	release_dongle(t_dongle *dongle, long cooldown)
{
	pthread_mutex_lock(&dongle->mutex);
	dongle->is_taken = false;
	dongle->available_at = get_time_ms() + cooldown;
	pthread_cond_broadcast(&dongle->cond);
	pthread_mutex_unlock(&dongle->mutex);
}

static void	lock_neighborhood(t_coder *coder, t_dongle *skip, bool lock)
{
	size_t		i;
	size_t		n;
	t_dongle	*dongle;

	i = 0;
	n = coder->sim->num_coders;
	while (i < n)
	{
		dongle = &coder->sim->dongles[i];
		if (dongle != skip && (dongle == coder->left_dongle
				|| dongle == coder->right_dongle
				|| dongle == &coder->sim->dongles[(coder->id + n - 2) % n]
				|| dongle == &coder->sim->dongles[(coder->id + 1) % n]))
		{
			if (lock)
				pthread_mutex_lock(&dongle->mutex);
			else
				pthread_mutex_unlock(&dongle->mutex);
		}
		i++;
	}
}

static bool	is_dongle_ready(t_coder *coder, t_dongle *d,
				long now, t_heap_node req)
{
	t_dongle	*other_d;

	if (d->is_taken || now < d->available_at)
		return (false);
	if (d->wait_queue.size == 0
		|| d->wait_queue.nodes[0].coder_id == coder->id)
		return (true);
	if (d->wait_queue.nodes[0].priority < req.priority)
		return (false);
	other_d = d->wait_queue.nodes[0].paired_dongle;
	return (other_d->is_taken || now < other_d->available_at);
}

static void	wait_on_dongle(t_coder *coder, long now, t_heap_node req)
{
	t_dongle		*hold;
	struct timespec	ts;

	hold = coder->left_dongle;
	if (is_dongle_ready(coder, hold, now, req))
		hold = coder->right_dongle;
	lock_neighborhood(coder, hold, false);
	if (!hold->is_taken && now < hold->available_at)
	{
		ts.tv_sec = hold->available_at / 1000;
		ts.tv_nsec = (hold->available_at % 1000) * 1000000L;
		pthread_cond_timedwait(&hold->cond, &hold->mutex, &ts);
	}
	else
		pthread_cond_wait(&hold->cond, &hold->mutex);
	pthread_mutex_unlock(&hold->mutex);
	lock_neighborhood(coder, NULL, true);
}

bool	acquire_both_dongles(t_coder *coder, t_heap_node req)
{
	long	now;
	bool	active;

	lock_neighborhood(coder, NULL, true);
	req.paired_dongle = coder->right_dongle;
	heap_push(&coder->left_dongle->wait_queue, req);
	req.paired_dongle = coder->left_dongle;
	heap_push(&coder->right_dongle->wait_queue, req);
	while (!is_sim_stopped(coder->sim))
	{
		now = get_time_ms();
		if (is_dongle_ready(coder, coder->left_dongle, now, req)
			&& is_dongle_ready(coder, coder->right_dongle, now, req))
			break ;
		wait_on_dongle(coder, now, req);
	}
	heap_remove_coder(&coder->left_dongle->wait_queue, coder->id);
	heap_remove_coder(&coder->right_dongle->wait_queue, coder->id);
	active = !is_sim_stopped(coder->sim);
	if (active)
		coder->left_dongle->is_taken = true;
	if (active)
		coder->right_dongle->is_taken = true;
	lock_neighborhood(coder, NULL, false);
	return (active);
}
